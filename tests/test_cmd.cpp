#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "../cmd.h"

class TestCmd : public QObject
{
    Q_OBJECT

private slots:
    void childReceivesLiteralArgumentsWithoutInheritedOptions()
    {
        QVERIFY(qputenv("XDELTA", "-c"));
        Cmd cmd;
        QSignalSpy finished(&cmd, &Cmd::commandFinished);
        // Use the positional argument literally, just as a patch path is passed to xdelta3.
        const QString path = "new image $1; backup.xdelta";
        cmd.runAsync("/bin/sh", {"-c", R"(test -z "$XDELTA" && printf '%s' "$1")", "probe", path}, Cmd::Quiet);
        QTRY_COMPARE(finished.size(), 1);
        const auto result = finished.takeFirst();
        QVERIFY(result.at(0).toBool());
        QCOMPARE(result.at(1).toString(), path);

        cmd.runAsync("/bin/sh", {"-c", "echo 'decode failed' >&2; exit 1"}, Cmd::Quiet);
        QTRY_COMPARE(finished.size(), 1);
        const auto failure = finished.takeFirst();
        QVERIFY(!failure.at(0).toBool());
        QCOMPARE(failure.at(1).toString(), "decode failed");
    }

    void missingProgramStillSignalsCompletion()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Cmd cmd;
        QSignalSpy finished(&cmd, &Cmd::commandFinished);
        cmd.runAsync(dir.filePath("missing-xdelta3"), {}, Cmd::Quiet);
        QVERIFY(finished.isEmpty());
        QTRY_COMPARE(finished.size(), 1);
        const auto result = finished.takeFirst();
        QVERIFY(!result.at(0).toBool());
        QVERIFY(!result.at(1).toString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestCmd)
#include "test_cmd.moc"
