#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QFileDialog>
#include <QListWidgetItem>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    QList<QUrl> mediaPlaylist;//自定义播放列表,这个在qt5里有QMediaPlayerlist 头文件更方便，QT6已经删除了，只能自定义
    int currentPlayIndex;
    QString durationTime;
    QString positionTime;

    // 播放模式枚举
    enum PlaybackMode {
        CurrentItemOnce,    // 单曲播放一次：当前曲目播放完后自动停止
        CurrentItemInLoop,  // 单曲循环：循环播放当前曲目，不会切换到下一首
        Sequential,         // 顺序播放：按列表顺序播放，播放完最后一首后停止
        Loop,               // 列表循环：按列表顺序循环播放，最后一首播完回到第一首
        Random              // 随机播放：随机选择列表中的曲目播放
    };
    PlaybackMode playbackMode;

    // 辅助方法
    void updateTimeDisplay();
    void playMediaAtIndex(int index);
    void playNext();
    void playPrevious();

private slots:
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onDurationChanged(qint64 duration);
    void onPositionChanged(qint64 position);
    void onListWidgetItemDoubleClicked(QListWidgetItem *item);
    void onPlaybackModeChanged(int index);
    void handlePlaybackEnd();
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    // UI 槽函数
    void on_open_clicked();
    void on_play_clicked();
    void on_pause_clicked();
    void on_stop_clicked();
    void on_previous_clicked();
    void on_next_clicked();
    void on_sound_clicked();
    void on_adjust_1_sliderMoved(int position);
};
#endif // MAINWINDOW_H
