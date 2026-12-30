#include "Changelog.h"

#include <QXmlStreamReader>

#include <utility>

using namespace Qt::StringLiterals;

namespace glate::shell {

namespace {

// Reads a <description> (the reader sits on its start tag) into the release's paragraph and lists.
void readDescription(QXmlStreamReader& xml, Release& release)
{
    QString heading;
    while (xml.readNextStartElement()) {
        if (xml.name() == u"p"_s) {
            const QString text = xml.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
            if (release.intro.isEmpty() && release.groups.isEmpty()) {
                release.intro = text;
            } else {
                heading = text;
            }
        } else if (xml.name() == u"ul"_s || xml.name() == u"ol"_s) {
            ReleaseGroup group{.heading = std::exchange(heading, QString()), .items = {}};
            while (xml.readNextStartElement()) {
                group.items.append(
                    xml.readElementText(QXmlStreamReader::IncludeChildElements).simplified());
            }
            release.groups.append(group);
        } else {
            xml.skipCurrentElement();
        }
    }
}

Release readRelease(QXmlStreamReader& xml)
{
    Release release;
    release.version = xml.attributes().value(u"version"_s).toString();
    release.date = xml.attributes().value(u"date"_s).toString();
    while (xml.readNextStartElement()) {
        if (xml.name() == u"description"_s) {
            readDescription(xml, release);
        } else {
            xml.skipCurrentElement();
        }
    }
    return release;
}

} // namespace

QList<Release> parseReleases(const QByteArray& metainfoXml)
{
    QList<Release> releases;
    QXmlStreamReader xml(metainfoXml);
    bool inReleases = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == u"releases"_s) {
            inReleases = true;
        } else if (xml.isEndElement() && xml.name() == u"releases"_s) {
            inReleases = false;
        } else if (inReleases && xml.isStartElement() && xml.name() == u"release"_s) {
            releases.append(readRelease(xml));
        }
    }
    if (xml.hasError()) {
        return {};
    }
    return releases;
}

bool shouldShowWhatsNew(const QString& seenVersion, const QString& currentVersion)
{
    return !seenVersion.isEmpty() && seenVersion != currentVersion;
}

qsizetype releaseIndexFor(const QList<Release>& releases, const QString& version)
{
    for (qsizetype i = 0; i < releases.size(); ++i) {
        if (releases.at(i).version == version) {
            return i;
        }
    }
    return releases.isEmpty() ? -1 : 0;
}

} // namespace glate::shell
