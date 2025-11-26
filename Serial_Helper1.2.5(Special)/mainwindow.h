#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>
#include <QObject>
#include <QDebug>
#include <QThread>
#include <QtCharts>
#include <QLineSeries>
#include <QValueAxis>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    QSerialPort *serial;

    void first_check();

private slots:

    void on_pushButton_openserial_clicked();

    void on_pushButton_checkserial_2_clicked();

    void on_pushButton_send_clicked();


    //手动连接槽函数
    //void SerialRecvMsg();
    void SerialRecvMsg2();
    void onTextEditChanged();

    void sendFixedData();

    void on_pushButton_cealshow_clicked();

    void on_pushButton_Set_clicked();

    void on_pushButton_Stop_clicked();


private:
    Ui::MainWindow *ui;
    QTimer *sendTimer;

    // 用于NowV的图表
    QChart *chartV;
    QLineSeries *seriesV;
    QChartView *chartViewV;

    // 用于NowA的图表
    QChart *chartA;
    QLineSeries *seriesA;
    QChartView *chartViewA;

    // 数据存储
    QList<double> dataPointsV;  // 存储NowV的历史数据
    QList<double> dataPointsA;  // 存储NowA的历史数据
    int maxDataPoints = 100;    // 最大显示点数

    bool m_isEditing = false;
    float m_currentOutV = 0.0f;
    float m_currentBeyP = 0.0f;
signals:

};


#endif // MAINWINDOW_H
