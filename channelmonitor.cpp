
#include "channelmonitor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QRandomGenerator>
#include <QDateTime>

ChannelMonitor::ChannelMonitor(QWidget *parent)
    : QWidget(parent)
{
    initializeChannels();

    setupGUI();

    scanTimer = new QTimer(this);

    // Scan virtual channels every second.
    scanTimer->setInterval(1000);

    connect(scanTimer,
            &QTimer::timeout,
            this,
            &ChannelMonitor::scanChannels);

    updateDisplay();
}

void ChannelMonitor::initializeChannels()
{
    channelQuality = {
        95, 65, 55, 40, 70, 96, 60,
        45, 75, 55, 90, 65, 50
    };
}

void ChannelMonitor::setupGUI()
{
    QVBoxLayout *mainLayout =
        new QVBoxLayout(this);

    QLabel *title = new QLabel(
        "VIRTUAL CHANNEL MONITOR");

    title->setAlignment(Qt::AlignCenter);

    title->setStyleSheet(
        "font-size:24px;"
        "font-weight:bold;"
        "color:#38bdf8;");

    mainLayout->addWidget(title);

    QLabel *mode = new QLabel(
        "SIMULATION MODE - Synthetic Channel Quality");

    mode->setAlignment(Qt::AlignCenter);

    mode->setStyleSheet("color:#fbbf24;");

    mainLayout->addWidget(mode);

    // Channel information

    QGroupBox *information =
        new QGroupBox("Active Channel Information");

    QGridLayout *infoLayout =
        new QGridLayout(information);

    channelLabel = new QLabel();
    frequencyLabel = new QLabel();
    qualityLabel = new QLabel();
    switchLabel = new QLabel();
    bestChannelLabel = new QLabel();

    QString valueStyle =
        "font-size:20px;"
        "font-weight:bold;"
        "color:#38bdf8;";

    channelLabel->setStyleSheet(valueStyle);
    frequencyLabel->setStyleSheet(valueStyle);
    qualityLabel->setStyleSheet(valueStyle);
    switchLabel->setStyleSheet(valueStyle);
    bestChannelLabel->setStyleSheet(valueStyle);

    infoLayout->addWidget(
        new QLabel("Active Channel"), 0, 0);

    infoLayout->addWidget(
        new QLabel("Frequency"), 0, 1);

    infoLayout->addWidget(
        new QLabel("Quality"), 0, 2);

    infoLayout->addWidget(channelLabel, 1, 0);
    infoLayout->addWidget(frequencyLabel, 1, 1);
    infoLayout->addWidget(qualityLabel, 1, 2);

    infoLayout->addWidget(
        new QLabel("Channel Switches"), 2, 0);

    infoLayout->addWidget(
        new QLabel("Best Channel"), 2, 1);

    infoLayout->addWidget(switchLabel, 3, 0);
    infoLayout->addWidget(bestChannelLabel, 3, 1);

    mainLayout->addWidget(information);

    // Channel quality bars

    QGroupBox *spectrum =
        new QGroupBox("2.4 GHz Virtual Channel Quality");

    QGridLayout *spectrumLayout =
        new QGridLayout(spectrum);

    for (int i = 0; i < 13; i++)
    {
        int channel = i + 1;

        int frequency = 2407 + 5 * channel;

        QLabel *label = new QLabel(
            QString("CH %1 | %2 MHz")
                .arg(channel)
                .arg(frequency));

        qualityBars[i] = new QProgressBar();

        qualityBars[i]->setRange(0, 100);

        qualityBars[i]->setTextVisible(true);

        qualityBars[i]->setFormat("%p%");

        qualityBars[i]->setMinimumHeight(19);

        spectrumLayout->addWidget(label, i, 0);

        spectrumLayout->addWidget(
            qualityBars[i], i, 1);
    }

    spectrumLayout->setColumnStretch(1, 1);

    mainLayout->addWidget(spectrum);

    // Channel controls

    QGroupBox *controls =
        new QGroupBox("Adaptive Channel Controls");

    QVBoxLayout *controlLayout =
        new QVBoxLayout(controls);

    autoSelection = new QCheckBox(
        "Automatic Channel Selection");

    autoSelection->setChecked(true);

    controlLayout->addWidget(autoSelection);

    QHBoxLayout *manualLayout =
        new QHBoxLayout();

    channelSelector = new QComboBox();

    for (int i = 1; i <= 13; i++)
    {
        channelSelector->addItem(
            QString("Channel %1").arg(i), i);
    }

    selectButton =
        new QPushButton("SELECT CHANNEL");

    manualLayout->addWidget(channelSelector);
    manualLayout->addWidget(selectButton);

    controlLayout->addLayout(manualLayout);

    poorQualityButton = new QPushButton(
        "SIMULATE POOR ACTIVE CHANNEL");

    poorQualityButton->setStyleSheet(
        "background-color:#b45309;"
        "padding:8px;");

    controlLayout->addWidget(poorQualityButton);

    mainLayout->addWidget(controls);

    // Channel event log

    mainLayout->addWidget(
        new QLabel("Channel Switching Log"));

    channelLog = new QPlainTextEdit();

    channelLog->setReadOnly(true);

    channelLog->setMaximumBlockCount(500);

    channelLog->setMinimumHeight(100);

    mainLayout->addWidget(channelLog, 1);

    connect(selectButton,
            &QPushButton::clicked,
            this,
            &ChannelMonitor::manualSelection);

    connect(poorQualityButton,
            &QPushButton::clicked,
            this,
            &ChannelMonitor::simulatePoorQuality);

    connect(autoSelection,
            &QCheckBox::toggled,
            this,
            [this](bool enabled)
            {
                appendLog(
                    enabled
                        ? "Automatic selection enabled."
                        : "Automatic selection disabled.");
            });
}

int ChannelMonitor::currentChannel() const
{
    return activeChannel;
}

int ChannelMonitor::currentFrequency() const
{
    return 2407 + 5 * activeChannel;
}

int ChannelMonitor::currentQuality() const
{
    return channelQuality[activeChannel - 1];
}

void ChannelMonitor::setRunning(bool enabled)
{
    if (running == enabled)
        return;

    running = enabled;

    if (running)
    {
        scanTimer->start();

        appendLog("Virtual channel monitoring started.");
    }
    else
    {
        scanTimer->stop();

        appendLog("Virtual channel monitoring stopped.");
    }
}

void ChannelMonitor::scanChannels()
{
    // Generate synthetic channel fluctuations.

    for (int i = 0; i < 13; i++)
    {
        int variation =
            QRandomGenerator::global()
                ->bounded(-4, 5);

        channelQuality[i] = qBound(
            10,
            channelQuality[i] + variation,
            100);
    }

    // Temporarily maintain poor quality
    // on the selected test channel.

    if (poorScansRemaining > 0)
    {
        channelQuality[poorChannel - 1] =
            QRandomGenerator::global()
                ->bounded(15, 31);

        poorScansRemaining--;
    }

    int bestChannel = findBestChannel();

    int activeQuality = currentQuality();

    int bestQuality =
        channelQuality[bestChannel - 1];

    bool cooldownComplete =
        !switchTimer.isValid() ||
        switchTimer.elapsed() >= 5000;

    // Rule-based adaptive channel selection.

    if (autoSelection->isChecked() &&
        activeQuality < 60 &&
        bestChannel != activeChannel &&
        bestQuality - activeQuality >= 15 &&
        cooldownComplete)
    {
        selectChannel(
            bestChannel,
            "Automatic quality-based selection");
    }

    updateDisplay();

    emit qualityChanged(currentQuality());
}

int ChannelMonitor::findBestChannel() const
{
    int best = activeChannel;

    for (int i = 0; i < 13; i++)
    {
        if (channelQuality[i] >
            channelQuality[best - 1])
        {
            best = i + 1;
        }
    }

    return best;
}

void ChannelMonitor::selectChannel(
    int channel,
    const QString &reason)
{
    if (channel < 1 || channel > 13)
        return;

    if (channel == activeChannel)
        return;

    int previousChannel = activeChannel;

    activeChannel = channel;

    switchCount++;

    switchTimer.start();

    appendLog(
        QString("CH %1 -> CH %2 | %3")
            .arg(previousChannel)
            .arg(activeChannel)
            .arg(reason));

    appendLog(
        QString("Frequency: %1 MHz | Quality: %2%")
            .arg(currentFrequency())
            .arg(currentQuality()));

    channelSelector->setCurrentIndex(
        activeChannel - 1);

    updateDisplay();

    emit channelChanged(
        currentChannel(),
        currentFrequency(),
        currentQuality());
}

void ChannelMonitor::manualSelection()
{
    // Manual selection disables automatic mode.

    autoSelection->setChecked(false);

    int channel =
        channelSelector->currentData().toInt();

    selectChannel(
        channel,
        "Manual channel selection");
}

void ChannelMonitor::simulatePoorQuality()
{
    if (!running)
    {
        appendLog(
            "Start simulation from Dashboard first.");

        return;
    }

    poorChannel = activeChannel;

    poorScansRemaining = 10;

    channelQuality[activeChannel - 1] = 20;

    appendLog(
        QString("Simulated poor quality on CH %1")
            .arg(activeChannel));

    updateDisplay();

    emit qualityChanged(currentQuality());
}

void ChannelMonitor::updateDisplay()
{
    channelLabel->setText(
        QString("CH %1").arg(activeChannel));

    frequencyLabel->setText(
        QString("%1 MHz").arg(currentFrequency()));

    qualityLabel->setText(
        QString("%1%").arg(currentQuality()));

    switchLabel->setText(
        QString::number(switchCount));

    bestChannelLabel->setText(
        QString("CH %1").arg(findBestChannel()));

    for (int i = 0; i < 13; i++)
    {
        int quality = channelQuality[i];

        QString color;

        if (i + 1 == activeChannel)
            color = "#38bdf8";
        else if (quality >= 80)
            color = "#22c55e";
        else if (quality >= 50)
            color = "#eab308";
        else
            color = "#ef4444";

        qualityBars[i]->setValue(quality);

        qualityBars[i]->setStyleSheet(
            QString(
                "QProgressBar {"
                "background:#1e293b;"
                "border:1px solid #475569;"
                "border-radius:4px;"
                "text-align:center;"
                "color:white;"
                "}"
                "QProgressBar::chunk {"
                "background:%1;"
                "border-radius:3px;"
                "}")
                .arg(color));
    }
}

void ChannelMonitor::appendLog(
    const QString &message)
{
    QString time =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss");

    channelLog->appendPlainText(
        "[" + time + "] " + message);
}

void ChannelMonitor::resetMonitor()
{
    scanTimer->stop();

    running = false;

    activeChannel = 1;

    switchCount = 0;

    poorChannel = 0;

    poorScansRemaining = 0;

    switchTimer.invalidate();

    initializeChannels();

    channelSelector->setCurrentIndex(0);

    autoSelection->setChecked(true);

    channelLog->clear();

    updateDisplay();

    appendLog("Channel monitor reset.");

    emit channelChanged(
        currentChannel(),
        currentFrequency(),
        currentQuality());
}
