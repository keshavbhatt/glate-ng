#include "audioexportdialog.h"

#include "Logging.h"
#include "sharewidget.h"
#include "ttsdownloader.h"
#include "voices.h"

#include <tk/ui/ui.h>

#include <QAudioOutput>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QMediaPlayer>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QUrl>

#include <cmath>
#include <functional>

using namespace tk::ui;

namespace {

struct Format {
  const char *name;
  const char *extension;
  const char *codec;
  bool hasBitrate;
};
constexpr Format kFormats[] = {{"MP3", "mp3", "libmp3lame", true},
                               {"WAV", "wav", "pcm_s16le", false},
                               {"FLAC", "flac", "flac", false},
                               {"M4A (AAC)", "m4a", "aac", true}};

// A slider under its name with its value beside it.
QWidget *sliderRow(const QString &name, LineSlider **slider, int least, int most,
                   const std::function<QString(int)> &words, QWidget *parent) {
  auto *row = new QWidget(parent);
  auto *layout = new QHBoxLayout(row);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(gap::items());
  QLabel *title = label(name, Role::Body, Tone::Text, row);
  int widest = scaled(80); // the sliders of the sheet start in one line
  for (const QString &other : {AudioExportDialog::tr("Speed"), AudioExportDialog::tr("Volume"),
                               AudioExportDialog::tr("Delay"), AudioExportDialog::tr("Strength")})
    widest = std::max(widest, title->fontMetrics().horizontalAdvance(other) + gap::items());
  title->setFixedWidth(widest);
  auto *line = new LineSlider(name, row);
  line->setRange(least, most);
  QLabel *value = label(words(most), Role::Body, Tone::Muted, row);
  value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  value->setFixedWidth(scaled(62));
  QObject::connect(line, &QSlider::valueChanged, value,
                   [value, words](int now) { value->setText(words(now)); });
  layout->addWidget(title);
  layout->addWidget(line, 1);
  layout->addWidget(value);
  *slider = line;
  return row;
}

} // namespace

QStringList ffmpegArguments(const QStringList &inputs, const AudioOptions &options,
                            const QString &output) {
  QStringList args{QStringLiteral("-y")};
  QString joined;
  for (int i = 0; i < inputs.size(); ++i) {
    args << QStringLiteral("-i") << inputs.at(i);
    joined += QStringLiteral("[%1:a]").arg(i);
  }
  QStringList chain{QStringLiteral("%1concat=n=%2:v=0:a=1").arg(joined).arg(inputs.size())};
  const auto number = [](double value) { return QString::number(value, 'f', 2); };
  const auto differs = [](double a, double b) { return std::abs(a - b) > 0.004; };
  if (differs(options.volume, 1.0))
    chain << QStringLiteral("volume=") + number(options.volume);
  if (differs(options.speed, 1.0))
    chain << QStringLiteral("atempo=") + number(qBound(0.5, options.speed, 2.0));
  if (options.echo)
    chain << QStringLiteral("aecho=0.8:0.9:%1:%2")
                 .arg(options.echoDelay)
                 .arg(number(qBound(0.01, options.echoDecay, 1.0)));
  if (options.fadeIn > 0.0)
    chain << QStringLiteral("afade=t=in:st=0:d=") + number(options.fadeIn);
  if (options.fadeOut > 0.0) // reversed, so the length need not be known
    chain << QStringLiteral("areverse")
          << QStringLiteral("afade=t=in:st=0:d=") + number(options.fadeOut)
          << QStringLiteral("areverse");
  args << QStringLiteral("-filter_complex") << chain.join(QLatin1Char(',')) + QStringLiteral("[out]")
       << QStringLiteral("-map") << QStringLiteral("[out]") << QStringLiteral("-c:a")
       << options.codec << QStringLiteral("-ar") << QString::number(options.sampleRate)
       << QStringLiteral("-ac") << QStringLiteral("2");
  if (options.bitrate > 0)
    args << QStringLiteral("-b:a") << QString::number(options.bitrate) + QLatin1Char('k');
  return args << output;
}

AudioExportDialog::AudioExportDialog(const QString &text, const QString &langCode, QWidget *parent)
    : Sheet(tr("Export as audio"), parent), m_text(text), m_langCode(langCode),
      m_speech(new TtsDownloader(this)), m_ffmpeg(new QProcess(this)),
      m_player(new QMediaPlayer(this)), m_audio(new QAudioOutput(this)) {
  setObjectName(QStringLiteral("audioExportSheet"));
  setWidthPx(560);
  m_choices = new QWidget(this);
  auto *column = new QVBoxLayout(m_choices);
  column->setContentsMargins(0, 0, 0, 0);
  column->setSpacing(gap::groups());
  body()->addWidget(m_choices);
  buildChoices();
  buildSound();
  buildFoot();
  loadChoices();

  m_player->setAudioOutput(m_audio);
  connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this] {
    const bool playing = m_player->playbackState() == QMediaPlayer::PlayingState;
    m_listen->setText(playing ? tr("Stop") : tr("Listen first"));
    setButtonIcon(m_listen, playing ? QStringLiteral("square") : QStringLiteral("play"));
  });
  connect(m_speech, &TtsDownloader::partStarted, this, [this](int part, int parts) {
    m_progress->setSweep(false);
    m_progress->setFraction(double(part - 1) / parts);
    m_progress->setCount(tr("%1 of %2 parts").arg(part).arg(parts));
  });
  connect(m_speech, &TtsDownloader::finished, this, [this](const QStringList &files) {
    m_parts = files;
    m_partsVoice = m_voice->currentIndex();
    render();
  });
  connect(m_speech, &TtsDownloader::failed, this, [this] {
    fail(tr("The speech service did not answer."));
  });
  connect(m_ffmpeg, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
    if (m_stage == Stage::Rendering)
      rendered(code == 0 && status == QProcess::NormalExit);
  });
  connect(m_ffmpeg, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart)
      fail(tr("ffmpeg, which makes the audio file, is not installed."));
  });
  // While it works, Cancel, Esc and Close stop the work first.
  setCloseGuard([this] {
    if (!isWorking())
      return true;
    stopWork();
    setStage(Stage::Idle);
    return false;
  });
  setStage(Stage::Idle);
}

AudioExportDialog::~AudioExportDialog() {
  saveChoices();
  m_player->disconnect(this);
  m_player->stop();
  stopWork();
}

// ── The choices ─────────────────────────────────────────────────────────────

void AudioExportDialog::buildChoices() {
  auto *grid = new QGridLayout;
  grid->setHorizontalSpacing(gap::groups());
  grid->setVerticalSpacing(gap::items());
  grid->setColumnStretch(0, 1);
  grid->setColumnStretch(1, 1);

  QStringList voices;
  for (const glate::voices::Voice &voice : glate::voices::offered(m_langCode))
    voices << voice.name;
  Field *voice = Field::combo(tr("Voice"), voices);
  m_voice = voice->comboBox();
  m_voice->setMaxVisibleItems(14);
  QStringList formats;
  for (const Format &format : kFormats)
    formats << QLatin1String(format.name);
  Field *format = Field::combo(tr("Format"), formats);
  m_format = format->comboBox();
  m_bitrateField = Field::combo(tr("Bitrate"));
  m_bitrate = m_bitrateField->comboBox();
  for (const int rate : {64, 96, 128, 160, 192, 256, 320})
    m_bitrate->addItem(tr("%1 kbps").arg(rate), rate);
  Field *sampleRate = Field::combo(tr("Sample rate"));
  m_sampleRate = sampleRate->comboBox();
  for (const int rate : {22050, 44100, 48000, 96000})
    m_sampleRate->addItem(tr("%1 kHz").arg(QLocale().toString(rate / 1000.0, 'g', 4)), rate);
  grid->addWidget(voice, 0, 0);
  grid->addWidget(format, 0, 1);
  grid->addWidget(sampleRate, 1, 0);
  grid->addWidget(m_bitrateField, 1, 1);
  static_cast<QVBoxLayout *>(m_choices->layout())->addLayout(grid);
  for (QComboBox *box : {m_voice, m_format, m_bitrate, m_sampleRate})
    connect(box, &QComboBox::currentIndexChanged, this, &AudioExportDialog::choicesChanged);
}

void AudioExportDialog::buildSound() {
  auto *column = new QVBoxLayout;
  column->setSpacing(gap::items());
  column->addWidget(sectionLabel(tr("Sound"), m_choices));
  const auto percent = [](int value) { return QStringLiteral("%1%").arg(value); };
  column->addWidget(sliderRow(
      tr("Speed"), &m_speed, 50, 200,
      [](int value) { return QLocale().toString(value / 100.0, 'f', 1) + QLatin1Char('x'); },
      m_choices));
  column->addWidget(sliderRow(tr("Volume"), &m_volume, 0, 200, percent, m_choices));

  auto *fades = new QGridLayout;
  fades->setHorizontalSpacing(gap::groups());
  fades->setColumnStretch(0, 1);
  fades->setColumnStretch(1, 1);
  const auto fade = [this, fades](const QString &name, int at) {
    auto *box = new QDoubleSpinBox;
    box->setRange(0.0, 10.0);
    box->setSingleStep(0.5);
    box->setDecimals(1);
    auto *field = new Field(name, box);
    field->setHelp(tr("Seconds."));
    fades->addWidget(field, 0, at);
    connect(box, &QDoubleSpinBox::valueChanged, this, &AudioExportDialog::choicesChanged);
    return box;
  };
  m_fadeIn = fade(tr("Fade in"), 0);
  m_fadeOut = fade(tr("Fade out"), 1);
  column->addLayout(fades);

  m_echo = new Switch(tr("Echo"), {}, m_choices);
  column->addWidget(m_echo);
  m_echoBox = new QWidget(m_choices);
  auto *echo = new QVBoxLayout(m_echoBox);
  echo->setContentsMargins(0, 0, 0, 0);
  echo->setSpacing(gap::items());
  echo->addWidget(sliderRow(
      tr("Delay"), &m_echoDelay, 50, 2000,
      [](int value) { return AudioExportDialog::tr("%1 ms").arg(value); }, m_echoBox));
  echo->addWidget(sliderRow(tr("Strength"), &m_echoDecay, 5, 95, percent, m_echoBox));
  m_echoBox->hide();
  column->addWidget(m_echoBox);
  connect(m_echo, &QAbstractButton::toggled, this, [this](bool on) {
    m_echoBox->setVisible(on);
    if (on)
      reveal(m_echoBox);
    choicesChanged();
  });
  for (LineSlider *slider : {m_speed, m_volume, m_echoDelay, m_echoDecay})
    connect(slider, &QSlider::valueChanged, this, &AudioExportDialog::choicesChanged);
  static_cast<QVBoxLayout *>(m_choices->layout())->addLayout(column);
}

void AudioExportDialog::buildFoot() {
  const FootButtons foot = setFoot(tr("Export..."));
  connect(foot.primary, &QPushButton::clicked, this, [this] {
    if (m_stage == Stage::Done)
      finish(true);
    else
      exportFile();
  });
  m_show = button(tr("Show in folder"), Kind::Default);
  connect(m_show, &QPushButton::clicked, this, [this] {
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_output).absolutePath()));
  });
  foot.row->insertWidget(foot.row->indexOf(foot.primary), m_show);
  m_progress = new ProgressLine(tr("Exporting the audio"));
  m_progress->setMinimumWidth(scaled(260));
  addFootLead(m_progress);
  m_listen = button(tr("Listen first"), Kind::Default, Size::Default, QStringLiteral("play"));
  m_listen->setToolTip(tr("Plays the text with these choices"));
  connect(m_listen, &QPushButton::clicked, this, &AudioExportDialog::listen);
  addFootLead(m_listen);
}

void AudioExportDialog::loadChoices() {
  const QSettings s;
  const auto get = [&s](const char *key, const QVariant &fallback) {
    return s.value(QStringLiteral("audio_export/") + QLatin1String(key), fallback);
  };
  const auto choose = [](QComboBox *box, int data) {
    const int index = box->findData(data);
    if (index >= 0)
      box->setCurrentIndex(index);
  };
  // The voice that reads this language; another one is for this file only.
  const QString reads = glate::voices::voiceFor(m_langCode).id;
  const QList<glate::voices::Voice> voices = glate::voices::offered(m_langCode);
  for (int i = 0; i < voices.size(); ++i)
    if (voices.at(i).id == reads)
      m_voice->setCurrentIndex(i);
  // Before 4.7 the list had two kinds of MP3, stored by their place in it.
  const int before = get("format", 0).toInt();
  const QString type =
      get("type", QStringList{"mp3", "mp3", "wav", "flac", "m4a"}.value(before, "mp3")).toString();
  for (int i = 0; i < int(std::size(kFormats)); ++i)
    if (type == QLatin1String(kFormats[i].extension))
      m_format->setCurrentIndex(i);
  // "192 kbps" and "44100 Hz" before 4.7
  choose(m_bitrate, 192);
  choose(m_sampleRate, 44100);
  choose(m_bitrate, get("bitrate", 192).toString().section(QLatin1Char(' '), 0, 0).toInt());
  choose(m_sampleRate, get("sample_rate", 44100).toString().section(QLatin1Char(' '), 0, 0).toInt());
  m_speed->setValue(qRound(get("speed", 1.0).toDouble() * 100));
  m_volume->setValue(qRound(get("volume", 1.0).toDouble() * 100));
  m_fadeIn->setValue(get("fade_in", 0.0).toDouble());
  m_fadeOut->setValue(get("fade_out", 0.0).toDouble());
  m_echoDelay->setValue(get("echo_delay", 500).toInt());
  m_echoDecay->setValue(get("echo_decay", 50).toInt());
  m_echo->setChecked(get("echo", false).toBool());
}

void AudioExportDialog::saveChoices() const {
  QSettings s;
  const auto put = [&s](const char *key, const QVariant &value) {
    s.setValue(QStringLiteral("audio_export/") + QLatin1String(key), value);
  };
  put("type", QLatin1String(kFormats[m_format->currentIndex()].extension));
  put("bitrate", m_bitrate->currentData());
  put("sample_rate", m_sampleRate->currentData());
  put("speed", m_speed->value() / 100.0);
  put("volume", m_volume->value() / 100.0);
  put("fade_in", m_fadeIn->value());
  put("fade_out", m_fadeOut->value());
  put("echo", m_echo->isChecked());
  put("echo_delay", m_echoDelay->value());
  put("echo_decay", m_echoDecay->value());
}

AudioOptions AudioExportDialog::options() const {
  const Format &format = kFormats[m_format->currentIndex()];
  AudioOptions made;
  made.codec = QLatin1String(format.codec);
  made.bitrate = format.hasBitrate ? m_bitrate->currentData().toInt() : 0;
  made.sampleRate = m_sampleRate->currentData().toInt();
  made.volume = m_volume->value() / 100.0;
  made.speed = m_speed->value() / 100.0;
  made.fadeIn = m_fadeIn->value();
  made.fadeOut = m_fadeOut->value();
  made.echo = m_echo->isChecked();
  made.echoDelay = m_echoDelay->value();
  made.echoDecay = m_echoDecay->value() / 100.0;
  return made;
}

// What was heard or saved no longer matches the choices.
void AudioExportDialog::choicesChanged() {
  m_bitrateField->setVisible(kFormats[m_format->currentIndex()].hasBitrate);
  m_player->stop();
  if (m_stage == Stage::Done || m_stage == Stage::Failed)
    setStage(Stage::Idle);
}

// ── The work ────────────────────────────────────────────────────────────────

void AudioExportDialog::listen() {
  if (m_player->playbackState() == QMediaPlayer::PlayingState)
    m_player->stop();
  else
    start(Purpose::Listen);
}

void AudioExportDialog::exportFile() {
  const QString extension = QLatin1String(kFormats[m_format->currentIndex()].extension);
  QSettings settings;
  const QString key = QStringLiteral("audio_export/last_dir");
  const QString folder =
      settings.value(key, QStandardPaths::writableLocation(QStandardPaths::MusicLocation))
          .toString();
  QString path = QFileDialog::getSaveFileName(
      this, tr("Export as audio"),
      QDir(folder).filePath(Share::fileNameFor(m_text) + QLatin1Char('.') + extension),
      tr("Audio files (*.%1)").arg(extension));
  if (path.isEmpty())
    return;
  settings.setValue(key, QFileInfo(path).absolutePath());
  m_output = path;
  start(Purpose::Export);
}

void AudioExportDialog::start(Purpose purpose) {
  m_player->stop();
  m_purpose = purpose;
  if (!m_parts.isEmpty() && m_partsVoice == m_voice->currentIndex()) {
    render();
    return;
  }
  m_parts.clear();
  const glate::voices::Voice voice =
      glate::voices::offered(m_langCode).value(m_voice->currentIndex());
  const QString language = !voice.accent.isEmpty() ? voice.accent
                           : m_langCode.isEmpty()  ? QStringLiteral("en")
                                                   : m_langCode;
  setStage(Stage::Speaking);
  m_speech->start(m_text, language, voice.gender);
}

void AudioExportDialog::render() {
  setStage(Stage::Rendering);
  AudioOptions made = options();
  QString output = m_dir.filePath(QStringLiteral("listen.wav"));
  if (m_purpose == Purpose::Listen) {
    made.codec = QStringLiteral("pcm_s16le");
    made.bitrate = 0;
  } else {
    // Written beside its place first, so a stop or a failure never harms an older file.
    output = m_dir.filePath(QStringLiteral("export.") + QFileInfo(m_output).suffix());
    if (QFileInfo(m_output).suffix().isEmpty())
      output += QLatin1String(kFormats[m_format->currentIndex()].extension);
  }
  m_player->setSource({}); // lets go of the last one
  m_ffmpeg->setProperty("output", output);
  m_ffmpeg->start(QStringLiteral("ffmpeg"), ffmpegArguments(m_parts, made, output));
}

void AudioExportDialog::rendered(bool ok) {
  const QString made = m_ffmpeg->property("output").toString();
  if (!ok) {
    qCWarning(glate::shell::lcSpeech).noquote()
        << "ffmpeg failed with code" << m_ffmpeg->exitCode();
    fail(tr("The audio could not be made. Try another format."));
    return;
  }
  if (m_purpose == Purpose::Listen) {
    setStage(Stage::Idle);
    m_player->setSource(QUrl::fromLocalFile(made));
    m_player->play();
    return;
  }
  if (QFile::exists(m_output) && !QFile::remove(m_output)) {
    fail(tr("Could not replace %1.").arg(QFileInfo(m_output).fileName()));
    return;
  }
  if (!QFile::copy(made, m_output)) {
    fail(tr("Could not write to %1.").arg(QFileInfo(m_output).dir().dirName()));
    return;
  }
  QFile::remove(made);
  setStage(Stage::Done);
}

void AudioExportDialog::fail(const QString &why) { setStage(Stage::Failed, why); }

void AudioExportDialog::stopWork() {
  const Stage was = m_stage;
  m_stage = Stage::Idle;
  if (was == Stage::Speaking)
    m_speech->cancel();
  if (m_ffmpeg->state() != QProcess::NotRunning) {
    m_ffmpeg->kill();
    m_ffmpeg->waitForFinished(2000);
  }
}

void AudioExportDialog::setStage(Stage stage, const QString &words) {
  m_stage = stage;
  const bool working = isWorking();
  m_choices->setEnabled(!working);
  m_progress->setVisible(working);
  m_progress->setWords(m_purpose == Purpose::Listen ? tr("Preparing the audio")
                                                    : tr("Exporting the audio"));
  if (stage == Stage::Rendering) {
    m_progress->setCount({});
    m_progress->setSweep(true);
  }
  m_listen->setVisible(stage == Stage::Idle);
  m_show->setVisible(stage == Stage::Done);
  cancelButton()->setVisible(stage != Stage::Done);
  primaryButton()->setVisible(!working);
  primaryButton()->setText(stage == Stage::Done     ? tr("Close")
                           : stage == Stage::Failed ? tr("Try again")
                                                    : tr("Export..."));
  const QFileInfo saved(m_output);
  if (stage == Stage::Done)
    setFootLine(State::Success,
                tr("Saved as %1 in %2.").arg(saved.fileName(), saved.dir().dirName()));
  else
    setFootLine(State::Error, words);
}
