#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , currentPlayIndex(-1)// 初始化当前播放索引为-1（未选择）
    , playbackMode(Loop)//初始化播放模式为循环模式
{
    ui->setupUi(this);

    // 初始化媒体播放器
    player = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);// 创建音频输出设备
    player->setAudioOutput(audioOutput); // 将音频输出设备关联到媒体播放器

    // 设置默认声音状态
    audioOutput->setMuted(false); // 默认不静音
    ui->sound->setText("🔊");     // 设置默认声音图标

    // 初始化播放模式下拉框
    ui->comboBox->addItem("列表循环", Loop);
    ui->comboBox->addItem("顺序播放", Sequential);
    ui->comboBox->addItem("随机播放", Random);
    ui->comboBox->addItem("单曲循环", CurrentItemInLoop);
    ui->comboBox->addItem("单曲一次", CurrentItemOnce);
    ui->comboBox->setCurrentIndex(0); // 默认选择列表循环


    // 连接信号槽
    connect(player, &QMediaPlayer::playbackStateChanged,
            this, &MainWindow::onPlaybackStateChanged);
    connect(player, &QMediaPlayer::durationChanged,
            this, &MainWindow::onDurationChanged);
    connect(player, &QMediaPlayer::positionChanged,
            this, &MainWindow::onPositionChanged);
    connect(player, &QMediaPlayer::mediaStatusChanged,
            this, &MainWindow::onMediaStatusChanged);
    connect(ui->listWidget_show, &QListWidget::itemDoubleClicked,
            this, &MainWindow::onListWidgetItemDoubleClicked);
    connect(ui->comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onPlaybackModeChanged);

    // 初始化UI状态，所有按钮的初始状态为false设为不可用
    ui->play->setEnabled(false);
    ui->pause->setEnabled(false);
    ui->stop->setEnabled(false);
    ui->previous->setEnabled(false);
    ui->next->setEnabled(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 播放模式改变槽函数
void MainWindow::onPlaybackModeChanged(int index)
{
    // 从comboBox的itemData中获取播放模式值
    playbackMode = static_cast<PlaybackMode>(ui->comboBox->itemData(index).toInt());
}

void MainWindow::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    //监听播放器状态，根据播放状态更新按钮可用状态
    ui->play->setEnabled(state != QMediaPlayer::PlayingState);//逻辑：如果播放器没有在播放，则启用播放按钮
    ui->pause->setEnabled(state == QMediaPlayer::PlayingState);//逻辑：只有播放器正在播放时，暂停按钮才可用
    ui->stop->setEnabled(state != QMediaPlayer::StoppedState);//逻辑：如果播放器没有停止，则启用停止按钮
}

// 媒体时长改变槽函数
void MainWindow::onDurationChanged(qint64 duration)
{
    // 设置进度条的最大值为媒体总时长
    ui->adjust_1->setMaximum(duration);

    int sec = duration / 1000;
    int min = sec / 60;
    sec = sec % 60;
    durationTime = QString::asprintf("%02d:%02d", min, sec);
    updateTimeDisplay();// 更新时间显示
}

// 播放位置改变槽函数
void MainWindow::onPositionChanged(qint64 position)
{
    // 如果用户没有在拖动进度条，则更新进度条位置
    if (!ui->adjust_1->isSliderDown()) {
        ui->adjust_1->setValue(position);
    }

    int sec = position / 1000;
    int min = sec / 60;
    sec = sec % 60;
    positionTime = QString::asprintf("%02d:%02d", min, sec);
    updateTimeDisplay();
}

// 媒体状态改变槽函数 - 处理播放结束后的自动切换
void MainWindow::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::EndOfMedia) {
        // 当前歌曲播放结束时，根据播放模式决定下一步行为
        handlePlaybackEnd();
    }
}

// 处理播放结束后的行为
void MainWindow::handlePlaybackEnd()
{
    if (mediaPlaylist.isEmpty()) return;

    switch (playbackMode) {
    case Sequential: // 顺序播放
        if (currentPlayIndex + 1 < mediaPlaylist.size()) {
            // 播放下一首
            playMediaAtIndex(currentPlayIndex + 1);
        } else {
            // 最后一首播放完毕，停止播放
            player->stop();
        }
        break;

    case Loop: // 列表循环
        // 播放下一首，如果是最后一首则循环到第一首
        playMediaAtIndex((currentPlayIndex + 1) % mediaPlaylist.size());
        break;

    case Random: // 随机播放
        // 随机选择一首歌播放
        if (mediaPlaylist.size() > 1) {
            int randomIndex;
            do {
                randomIndex = QRandomGenerator::global()->bounded(mediaPlaylist.size());
            } while (randomIndex == currentPlayIndex);
            playMediaAtIndex(randomIndex);
        } else {
            // 只有一首歌，重新播放
            playMediaAtIndex(0);
        }
        break;

    case CurrentItemInLoop: // 单曲循环
        // 重新播放当前歌曲
        playMediaAtIndex(currentPlayIndex);
        break;

    case CurrentItemOnce: // 单曲播放一次
        // 停止播放
        player->stop();
        break;
    }
}

void MainWindow::updateTimeDisplay()
{
    ui->label_2->setText(positionTime + " / " + durationTime);
}

// 列表项双击槽函数
void MainWindow::onListWidgetItemDoubleClicked(QListWidgetItem *item)
{
    // 获取双击的项索引并播放对应媒体,也就是双击选中列表中的曲目
    int index = ui->listWidget_show->row(item);
    playMediaAtIndex(index);
}

// 播放指定索引的媒体
void MainWindow::playMediaAtIndex(int index)
{
    if (index >= 0 && index < mediaPlaylist.size()) {
        currentPlayIndex = index; // 更新当前播放索引
        player->setSource(mediaPlaylist.at(index));// 设置媒体源
        player->play(); // 开始播放

        // 更新UI显示
        QListWidgetItem *item = ui->listWidget_show->item(index);
        if (item) {
            ui->label->setText(item->text()); // 显示当前播放的媒体名称
        }
        ui->listWidget_show->setCurrentRow(index);// 高亮显示当前播放项
    }
}

// 下一曲 - 只负责简单的顺序切换
void MainWindow::playNext()
{
    if (mediaPlaylist.isEmpty()) return;

    // 简单顺序切换：播放下一首，如果是最后一首则循环到第一首
    int nextIndex = (currentPlayIndex + 1) % mediaPlaylist.size();
    playMediaAtIndex(nextIndex);
}

// 上一曲 - 只负责简单的顺序切换
void MainWindow::playPrevious()
{
    if (mediaPlaylist.isEmpty()) return;

    // 简单顺序切换：播放上一首，如果是第一首则循环到最后一首
    int prevIndex = (currentPlayIndex - 1 + mediaPlaylist.size()) % mediaPlaylist.size();
    playMediaAtIndex(prevIndex);
}

void MainWindow::on_open_clicked()
{
    QString currentPath = QDir::homePath();
    QString dlgTitle = "请选择音频文件:";
    QString filter = "音频文件 (*.mp3 *.wav *.flac *.ogg *.aac);;所有文件 (*.*)";

    QStringList fileList = QFileDialog::getOpenFileNames(this, dlgTitle, currentPath, filter);

    if (fileList.isEmpty()) return;

    for (const QString &filePath : fileList) {
        QUrl fileUrl = QUrl::fromLocalFile(filePath);
        if (!mediaPlaylist.contains(fileUrl)) {
            mediaPlaylist.append(fileUrl);

            QFileInfo fileInfo(filePath);
            ui->listWidget_show->addItem(fileInfo.fileName());
        }
    }

    // 启用控制按钮
    bool hasTracks = !mediaPlaylist.isEmpty();
    ui->play->setEnabled(hasTracks);
    ui->previous->setEnabled(hasTracks);
    ui->next->setEnabled(hasTracks);

    // 如果有曲目且播放器未在播放，设置第一首为当前曲目
    if (hasTracks && player->playbackState() != QMediaPlayer::PlayingState) {
        currentPlayIndex = 0;
        player->setSource(mediaPlaylist.first());
        ui->listWidget_show->setCurrentRow(0);
        QListWidgetItem *item = ui->listWidget_show->item(0);
        if (item) {
            ui->label->setText(item->text());
        }
    }
}

void MainWindow::on_play_clicked()
{
    if (player->playbackState() == QMediaPlayer::PausedState) {
        player->play();
    } else if (currentPlayIndex >= 0 && currentPlayIndex < mediaPlaylist.size()) {
        playMediaAtIndex(currentPlayIndex);
    } else if (!mediaPlaylist.isEmpty()) {
        playMediaAtIndex(0);
    }
}

void MainWindow::on_pause_clicked()
{
    player->pause();
}

void MainWindow::on_stop_clicked()
{
    player->stop();
    ui->adjust_1->setValue(0);
    positionTime = "00:00";
    updateTimeDisplay();
}

void MainWindow::on_previous_clicked()
{
    playPrevious();
}

void MainWindow::on_next_clicked()
{
    playNext();
}

void MainWindow::on_sound_clicked()
{

    // 静音/取消静音
    bool muted = audioOutput->isMuted();
    audioOutput->setMuted(!muted);
    ui->sound->setText(muted ? "🔊" : "🔇");
}

void MainWindow::on_adjust_1_sliderMoved(int position)
{
    player->setPosition(position);
}
