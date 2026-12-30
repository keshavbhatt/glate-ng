#pragma once

#include <tk/ui/overlays.h>

#include <QProcess>
#include <QStringList>
#include <QTemporaryDir>

class QAudioOutput;
class QComboBox;
class QDoubleSpinBox;
class QMediaPlayer;
class TtsDownloader;

namespace tk::ui {
class Field;
class LineSlider;
class ProgressLine;
class Switch;
} // namespace tk::ui

// What to make of the spoken text: the kind of file and what is done to the sound.
struct AudioOptions {
  QString codec = QStringLiteral("libmp3lame");
  int bitrate = 192; // kbps; 0 for a format without one
  int sampleRate = 44100;
  double volume = 1.0;
  double speed = 1.0; // 0.5 to 2
  double fadeIn = 0.0;
  double fadeOut = 0.0; // seconds
  bool echo = false;
  int echoDelay = 500; // ms
  double echoDecay = 0.5;
};

// The arguments that make ffmpeg join `inputs`, apply `options` and write `output`.
[[nodiscard]] QStringList ffmpegArguments(const QStringList &inputs, const AudioOptions &options,
                                          const QString &output);

// Export as audio (DOCS/mocks/share.html): the text read aloud, listened to first or written to
// a file. Everything that shapes the sound is chosen before anything starts.
class AudioExportDialog : public tk::ui::Sheet {
  Q_OBJECT

public:
  AudioExportDialog(const QString &text, const QString &langCode, QWidget *parent = nullptr);
  ~AudioExportDialog() override;

private:
  enum class Stage { Idle, Speaking, Rendering, Done, Failed };
  enum class Purpose { Listen, Export };

  void buildChoices();
  void buildSound();
  void buildFoot();
  void loadChoices();
  void saveChoices() const;
  [[nodiscard]] AudioOptions options() const;
  void choicesChanged();

  void listen();
  void exportFile();
  void start(Purpose purpose);
  void render();
  void rendered(bool ok);
  void fail(const QString &why);
  void stopWork();
  void setStage(Stage stage, const QString &words = {});
  [[nodiscard]] bool isWorking() const {
    return m_stage == Stage::Speaking || m_stage == Stage::Rendering;
  }

  QString m_text;
  QString m_langCode;
  Stage m_stage = Stage::Idle;
  Purpose m_purpose = Purpose::Export;

  QWidget *m_choices = nullptr;
  QComboBox *m_voice = nullptr;
  QComboBox *m_format = nullptr;
  tk::ui::Field *m_bitrateField = nullptr;
  QComboBox *m_bitrate = nullptr;
  QComboBox *m_sampleRate = nullptr;
  tk::ui::LineSlider *m_speed = nullptr;
  tk::ui::LineSlider *m_volume = nullptr;
  QDoubleSpinBox *m_fadeIn = nullptr;
  QDoubleSpinBox *m_fadeOut = nullptr;
  tk::ui::Switch *m_echo = nullptr;
  QWidget *m_echoBox = nullptr;
  tk::ui::LineSlider *m_echoDelay = nullptr;
  tk::ui::LineSlider *m_echoDecay = nullptr;

  QPushButton *m_listen = nullptr;
  QPushButton *m_show = nullptr;
  tk::ui::ProgressLine *m_progress = nullptr;

  TtsDownloader *m_speech = nullptr;
  QStringList m_parts; // the spoken text, in the voice `m_partsVoice`
  int m_partsVoice = -1;
  QProcess *m_ffmpeg = nullptr;
  QTemporaryDir m_dir;
  QString m_output;
  QMediaPlayer *m_player = nullptr;
  QAudioOutput *m_audio = nullptr;
};
