
#ifndef CHANNELMONITOR_H
#define CHANNELMONITOR_H

#include <QWidget>
#include <QTimer>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QElapsedTimer>

#include <array>

class ChannelMonitor : public QWidget
{
    Q_OBJECT

public:
    explicit ChannelMonitor(QWidget *parent = nullptr);

    int currentChannel() const;

    int currentFrequency() const;

    int currentQuality() const;

    void setRunning(bool enabled);

    void resetMonitor();

signals:
    void channelChanged(
        int channel,
        int frequency,
        int quality);

    void qualityChanged(int quality);

private slots:
    void scanChannels();

    void manualSelection();

    void simulatePoorQuality();

private:
    std::array<int, 13> channelQuality;

    std::array<QProgressBar *, 13> qualityBars;

    int activeChannel = 1;

    int switchCount = 0;

    int poorChannel = 0;

    int poorScansRemaining = 0;

    bool running = false;

    QTimer *scanTimer;

    QElapsedTimer switchTimer;

    QLabel *channelLabel;
    QLabel *frequencyLabel;
    QLabel *qualityLabel;
    QLabel *switchLabel;
    QLabel *bestChannelLabel;

    QComboBox *channelSelector;

    QCheckBox *autoSelection;

    QPushButton *selectButton;

    QPushButton *poorQualityButton;

    QPlainTextEdit *channelLog;

    void setupGUI();

    void initializeChannels();

    void updateDisplay();

    void selectChannel(
        int channel,
        const QString &reason);

    int findBestChannel() const;

    void appendLog(const QString &message);
};

#endif
