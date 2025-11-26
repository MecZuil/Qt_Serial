#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QSerialPort>
#include <QSerialPortInfo>
#include "QDebug"
#include <QMessageBox>
#include <QDateTime>
#include <QAbstractItemView>
#include <QRandomGenerator>

#include <QtCharts>
#include <QLineSeries>
#include <QValueAxis>

#include <QApplication>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //this->setStyleSheet("QMainWindow { background-image: url(:/icons/res/sea.png); }");
    //this->setLayout(ui->horizontalLayout);

    serial = new QSerialPort(this);
    //将槽函数与信号进行连接
    //connect(serial, SIGNAL(readyRead()), this, SLOT(SerialRecvMsg()));
    connect(serial, SIGNAL(readyRead()), this, SLOT(SerialRecvMsg2()));

    connect(ui->plainTextEdit_OutV, &QPlainTextEdit::textChanged, this, &MainWindow::onTextEditChanged);
    connect(ui->plainTextEdit_BeyProt, &QPlainTextEdit::textChanged, this, &MainWindow::onTextEditChanged);
    //定时器连接到发送数据
    sendTimer = new QTimer(this);
    connect(sendTimer, &QTimer::timeout, this, &MainWindow::sendFixedData);
    //标题对齐
    ui->label_2->setAlignment(Qt::AlignCenter);
    ui->label_Title->setAlignment(Qt::AlignCenter);
    // 初始化NowV图表
    chartV = new QChart();
    seriesV = new QLineSeries();
    chartV->addSeries(seriesV);
    chartV->createDefaultAxes();  //创建坐标轴
    chartV->axisX()->setRange(0, maxDataPoints);
    chartV->axisY()->setRange(0, 50);  // 调整Y轴上限
    chartViewV = new QChartView(chartV);
    chartViewV->setRenderHint(QPainter::Antialiasing);

    // 初始化NowA图表
    chartA = new QChart();
    seriesA = new QLineSeries();
    chartA->addSeries(seriesA);
    chartA->createDefaultAxes();
    chartA->axisX()->setRange(0, maxDataPoints);
    chartA->axisY()->setRange(0, 5);   // 调整Y轴上限
    chartViewA = new QChartView(chartA);
    chartViewA->setRenderHint(QPainter::Antialiasing);

    // 将图表添加到对应的widget
    QVBoxLayout *layoutV = new QVBoxLayout(ui->widget_ForV);
    layoutV->addWidget(chartViewV);
    ui->widget_ForV->setLayout(layoutV);

    QVBoxLayout *layoutA = new QVBoxLayout(ui->widget_ForA);
    layoutA->addWidget(chartViewA);
    ui->widget_ForA->setLayout(layoutA);

    chartV->setTitle("电压实时曲线");
    chartV->legend()->hide();  //隐藏图例
    chartV->setTheme(QChart::ChartThemeLight);  //设置主题

    chartA->setTitle("电流实时曲线");
    chartA->legend()->hide();
    chartA->setTheme(QChart::ChartThemeLight);

    // 设置线条颜色
    seriesV->setColor(Qt::blue);
    seriesA->setColor(Qt::red);
}

MainWindow::~MainWindow()
{
    sendTimer->stop();
    delete sendTimer;
    delete ui;
    delete chartViewV;
    delete chartViewA;
}

//打开串口按钮
void MainWindow::on_pushButton_openserial_clicked()
{
    if(ui->pushButton_openserial->text()==QString("打开串口"))
        {
            //设置串口号
            serial->setPortName(ui->ComboBox_Serialnum->currentText().split("-").first());
            //qDebug()<<"设置的串口:"<<ui->ComboBox_Serialnum->currentText().split("-").first();
            //设置波特率
            serial->setBaudRate(ui->ComboBox_Botenum->currentText().toInt());
            //qDebug()<<"123"<<ui->Label_serial->text();
            //设置数据位
            serial->setDataBits(QSerialPort::Data8);
            //设置停止位
            serial->setStopBits(QSerialPort::OneStop);
            //设置奇偶校验位
            serial->setParity(QSerialPort::NoParity);
            //设置流控制
            serial->setFlowControl(QSerialPort::NoFlowControl);

            if(serial->open(QIODevice::ReadWrite)==true){//以读写方式打开串口

                //打开串口的按钮显示变成“关闭串口”
                ui->pushButton_openserial->setText("关闭串口");
                //端口号下拉无法选中
                ui->ComboBox_Serialnum->setEnabled(false);
                //设置定时时间400毫秒
                sendTimer->start(400);
            }
            else{
                QMessageBox::critical(this, "错误提示", "串口打开失败！！！\r\n该串口可能被占用\r\n请选择正确的串口");
            }
        }
    else if(ui->pushButton_openserial->text() == QString("关闭串口"))
        {
            // 关闭串口

           serial->close();
           sendTimer->stop(); // 停止定时器
            // 更新UI状态
            ui->pushButton_openserial->setText("打开串口");
            ui->ComboBox_Serialnum->setEnabled(true);
        }
        /*else if(ui->pushButton_openserial->text()==QString("关闭串口"))
        {
            serial->close();
            ui->pushButton_openserial->setText("打开串口");
            ui->ComboBox_Serialnum->setEnabled(true);
        }*/
}

//扫描存在的串口按钮
void MainWindow::on_pushButton_checkserial_2_clicked()
{
    ui->ComboBox_Serialnum->clear();
       foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
               QString displayText;

               // 基础信息
               displayText = info.portName() + "-" + info.description();

               // 系统特定扩展信息
               #ifdef Q_OS_WIN
               displayText += " | Windows设备";
               #elif defined(Q_OS_LINUX)
               displayText += " | Linux设备路径: " + info.systemLocation();
               #elif defined(Q_OS_MACOS)
               displayText += " | macOS设备";
               #endif

               // 添加其他通用信息
               //if (!info.manufacturer().isEmpty()) {过流
               //    displayText += " | 制造商: " + info.manufacturer();
               //}
               //if (!info.serialNumber().isEmpty()) {
               //    displayText += " | 序列号: " + info.serialNumber();
               //}

               ui->ComboBox_Serialnum->addItem(displayText);
           }


           //ui->ComboBox_Serialnum->setSizeAdjustPolicy(QComboBox::AdjustToContents);
           int max_len=0;
           for(int idx=0;idx<ui->ComboBox_Serialnum->count();idx++)
           {
               if(max_len<ui->ComboBox_Serialnum->itemText(idx).length())
                   max_len = ui->ComboBox_Serialnum->itemText(idx).length();
           }
           ui->ComboBox_Serialnum->view()->setFixedWidth(max_len*10);


/*    foreach(const QSerialPortInfo &info, QSerialPortInfo::availablePorts())
    {
        ui->ComboBox_Serialnum->addItem(info.portName());
        qDebug()<<"扫描存在的串口:"<<info.portName();

    }*/
}

//发送文本按键（改成清除窗口2）
void MainWindow::on_pushButton_send_clicked()
{
    ui->plainTextEdit_revmes->clear();

    /*QByteArray sendmessage;
    QString str_rev1;

    sendmessage = ui->textEdit_send->toPlainText().toLocal8Bit().data();
    int a = serial->write(sendmessage);

    if(a < 0){
        ui->plainTextEdit_revmes->appendPlainText("\r\n发送失败，请检查");
    }
    else{
        QDateTime nowtime = QDateTime::currentDateTime();
        str_rev1 = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 发->";
        str_rev1 += QString::fromLocal8Bit(sendmessage);
        ui->plainTextEdit_revmes->appendPlainText(str_rev1);
    }*/
}

//接收数据（专版）
void MainWindow::SerialRecvMsg2()
{
    QByteArray recbuf;
    QString str_rev;

    // 滤波用的静态变量
    static QMap<QString, float> lastValues; // 存储每个通道的上一次值

    if(serial->bytesAvailable() > 0)
    {
        recbuf = serial->readAll();

        if(!recbuf.isEmpty())
        {
            QString data = QString::fromLocal8Bit(recbuf);
            QRegularExpression re("([A-Z])(-?\\d+\\.?\\d*)");
            QRegularExpressionMatchIterator it = re.globalMatch(data);

            while (it.hasNext()) {
                QRegularExpressionMatch match = it.next();
                QString prefix = match.captured(1);
                float value = match.captured(2).toFloat();
                float filteredValue = value; // 默认使用原始值

                // 计算滤波后的值（当前值和上一次值的平均）
                if(lastValues.contains(prefix)) {
                    filteredValue = (value + lastValues[prefix]) / 2.0f;
                }
                lastValues[prefix] = value; // 更新上一次的值

                if (prefix == "A") {
                    ui->plainTextEdit_EnV->setPlainText(QString::number(filteredValue*(3.43/4095)/0.062667, 'f', 2));
                }
                else if (prefix == "B") {
                    ui->plainTextEdit_OutV->setPlainText(QString::number(value/100, 'f', 2));
                }
                else if (prefix == "C") {
                    ui->plainTextEdit_BeyProt->setPlainText(QString::number(value/100, 'f', 2));
                }
                else if (prefix == "D") {
                    float displayValue = filteredValue*(3.43/4095)/0.062667;
                    ui->plainTextEdit_NowV->setPlainText(QString::number(displayValue, 'f', 2));
                    dataPointsV.append(displayValue);
                    if(dataPointsV.size() > maxDataPoints) {
                        dataPointsV.removeFirst();
                    }

                    seriesV->clear();
                    for(int i = 0; i < dataPointsV.size(); i++) {
                        seriesV->append(i, dataPointsV[i]);
                    }

                    chartV->axisY()->setRange(*std::min_element(dataPointsV.begin(), dataPointsV.end()) * 0.9,
                                           *std::max_element(dataPointsV.begin(), dataPointsV.end()) * 1.1);
                }
                else if (prefix == "E") {
                    float displayValue = filteredValue*(3.43/4095)/0.62;
                    ui->plainTextEdit_NowA->setPlainText(QString::number(displayValue, 'f', 2));
                    dataPointsA.append(displayValue);
                    if(dataPointsA.size() > maxDataPoints) {
                        dataPointsA.removeFirst();
                    }

                    seriesA->clear();
                    for(int i = 0; i < dataPointsA.size(); i++) {
                        seriesA->append(i, dataPointsA[i]);
                    }

                    chartA->axisY()->setRange(*std::min_element(dataPointsA.begin(), dataPointsA.end()) * 0.9,
                                           *std::max_element(dataPointsA.begin(), dataPointsA.end()) * 1.1);
                }
                else if (prefix == "F") {
                    QString status;
/*                    switch(static_cast<int>(filteredValue)) {
                        case 0: status = "正常"; break;
                        case 1: status = "过流"; break;
                        case 2: status = "过压"; break;
                        case 3: status = "掉线"; break;
                    }
                    ui->label_2->setText(status);
                    ui->label_2->setStyleSheet(QString("background-color: %1; font-size:40px")
                                             .arg(status == "正常" ? "white" :
                                                  status == "掉线" ? "red" : "yellow"));*/
                }
            }

            QDateTime nowtime = QDateTime::currentDateTime();
            str_rev = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 收<- " + QString::fromLocal8Bit(recbuf);
            ui->plainTextEdit_revmes->appendPlainText(str_rev);

            if(ui->checkBox_OpenSave->checkState() == Qt::Checked) {
                QFile file("rec.txt");
                if(file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                    QTextStream out(&file);
                    out << "[" << nowtime.toString("yyyy-MM-dd hh:mm:ss") << "] "
                        << QString::fromLocal8Bit(recbuf) << "\n";
                    file.close();
                }
            }
        }
    }
    else {
        qDebug() << "接受数据出错2" << serial->bytesAvailable();
    }
}

/*void MainWindow::SerialRecvMsg2()
{
    QByteArray recbuf;
       QString str_rev;
         if(serial->bytesAvailable() > 0)
         {
             //recbuf.remove(0,recbuf.length()); //清理原先缓存数据
             //qDebug()<<"121213";
             recbuf = serial->readAll(); //读取数据

             if(!recbuf.isEmpty())
             {
                 QString data = QString::fromLocal8Bit(recbuf); // 数据转QString类型

                            // 使用正则表达式匹配所有字母+数字的组合
                            QRegularExpression re("([A-Z])(-?\\d+\\.?\\d*)"); // 匹配字母后跟数字（可含负号和小数）
                            QRegularExpressionMatchIterator it = re.globalMatch(data);

                            while (it.hasNext()) {
                                QRegularExpressionMatch match = it.next();
                                QString prefix = match.captured(1); // 获取前缀字母
                                float value = match.captured(2).toFloat(); // 获取数值

                                // 根据前缀字母更新对应的控件
                                if (prefix == "A") {
                                    ui->plainTextEdit_EnV->setPlainText(QString::number(value*(3.3/4095)/0.62, 'f', 2));
                                }
                                else if (prefix == "B") {
                                    ui->plainTextEdit_OutV->setPlainText(QString::number(value/100, 'f', 2));
                                }
                                else if (prefix == "C") {
                                    ui->plainTextEdit_BeyProt->setPlainText(QString::number(value/100, 'f', 2));
                                }
                                else if (prefix == "D") {
                                    ui->plainTextEdit_NowV->setPlainText(QString::number(value*(3.3/4095)/0.062667, 'f', 2));
                                    dataPointsV.append(value*(3.3/4095)/0.062667);
                                    if(dataPointsV.size() > maxDataPoints) {
                                        dataPointsV.removeFirst();
                                    }

                                    seriesV->clear();
                                    for(int i = 0; i < dataPointsV.size(); i++) {
                                        seriesV->append(i, dataPointsV[i]);
                                    }

                                    // 自动调整Y轴范围
                                    chartV->axisY()->setRange(*std::min_element(dataPointsV.begin(), dataPointsV.end()) * 0.9,
                                                           *std::max_element(dataPointsV.begin(), dataPointsV.end()) * 1.1);
                                }
                                else if (prefix == "E") {
                                    ui->plainTextEdit_NowA->setPlainText(QString::number(value/100, 'f', 2));
                                    dataPointsA.append(value/100, 'f', 2);
                                    if(dataPointsA.size() > maxDataPoints) {
                                        dataPointsA.removeFirst();
                                    }

                                    seriesA->clear();
                                    for(int i = 0; i < dataPointsA.size(); i++) {
                                        seriesA->append(i, dataPointsA[i]);
                                    }

                                    // 自动调整Y轴范围
                                    chartA->axisY()->setRange(*std::min_element(dataPointsA.begin(), dataPointsA.end()) * 0.9,
                                                           *std::max_element(dataPointsA.begin(), dataPointsA.end()) * 1.1);
                                }
                                else if (prefix == "F") {
                                    QString status;

                                    switch(static_cast<int>(value)) {
                                        case 0:
                                            status = "正常";
                                            ui->label_2->setStyleSheet("background-color: white;font-size:40px");
                                            break;
                                         case 1:
                                            status = "过流";
                                            ui->label_2->setStyleSheet("background-color: yellow;font-size:40px");
                                            break;
                                        case 2:
                                            status = "过压";
                                            ui->label_2->setStyleSheet("background-color: yellow;font-size:40px");
                                            break;
                                        case 3:
                                            status = "掉线";
                                            ui->label_2->setStyleSheet("background-color: red;font-size:40px");
                                            break;
                                        }
                                        ui->label_2->setText(status);
                                }

                 }
                 QDateTime nowtime = QDateTime::currentDateTime();
                 str_rev = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 收<- ";
                 str_rev += QString::fromLocal8Bit(recbuf); // 显示提取的数值
                 ui->plainTextEdit_revmes->appendPlainText(str_rev);
                 // 检查是否启用保存功能
                 if(ui->checkBox_OpenSave->checkState() == Qt::Checked) {
                     QFile file("rec.txt");
                     if(file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                         QTextStream out(&file);
                         // 写入时间戳和数据
                         out << "[" << nowtime.toString("yyyy-MM-dd hh:mm:ss") << "] "
                             << QString::fromLocal8Bit(recbuf) << "\n";
                         file.close();
                     } else {
                         qDebug() << "无法打开rec.txt文件";
                     }


             }
         }else
         {
             qDebug()<<"接受数据出错2" + QString::number(serial->bytesAvailable());
         }
       //QDateTime nowtime = QDateTime::currentDateTime();
       //str_rev = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 收<-";
       //str_rev += QString::fromLocal8Bit(recbuf);
       //ui->plainTextEdit_revmes->appendPlainText(str_rev); //将接受的数据显示出来,uft8转文本

    }
}*/

//接收数据
/*
void MainWindow::SerialRecvMsg()
{
    QByteArray recbuf;
       QString str_rev;
         if(serial->bytesAvailable() > 0)
         {
             //recbuf.remove(0,recbuf.length()); //清理原先缓存数据
             qDebug()<<"121213";
             recbuf = serial->readAll(); //读取数据
             if(!recbuf.isEmpty())
             {
                 QDateTime nowtime = QDateTime::currentDateTime();
                 str_rev = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 收<-";
                 str_rev += QString::fromLocal8Bit(recbuf);
                 ui->plainTextEdit_revmes->appendPlainText(str_rev); //将接受的数据显示出来,uft8转文本
             }
         }else
         {
             qDebug()<<"接受数据出错" + QString::number(serial->bytesAvailable());
         }


}
*/

//清理文本窗口
void MainWindow::on_pushButton_cealshow_clicked()
{
    ui->textEdit_send->clear();
}

//专用功能初始启动
void MainWindow::first_check()
{
    on_pushButton_checkserial_2_clicked();  //检查存在的串口

    //on_pushButton_openserial_clicked(); //串口初始化
}
//设置（专用）
void MainWindow::on_pushButton_Set_clicked()
{
    QString OutV = ui->plainTextEdit_OutV->toPlainText();
    QString BeyP = ui->plainTextEdit_BeyProt->toPlainText();

    float outVoltage = OutV.toFloat();
    float beyptage = BeyP.toFloat();
    if(outVoltage > 40.0f) {
        QMessageBox::warning(this, "电压超出范围", "电压超出最大值40V！");
        return; // 不执行后续设置操作
    }
    else if(beyptage > 5.0f) {
        QMessageBox::warning(this, "电路超出范围", "电流超出最大值5A！");
        return; // 不执行后续设置操作
    }
    else if(beyptage * outVoltage > 50.0f) {
        QMessageBox::warning(this, "功率超载", "功率超出最大值50W！");
        return; // 不执行后续设置操作
    }

    // 更新当前值
    m_currentOutV = OutV.toFloat();
    m_currentBeyP = BeyP.toFloat();
    m_isEditing = false;

    int voltage = static_cast<int>(m_currentOutV * 100);
    int current = static_cast<int>(m_currentBeyP * 100);

    // 构造二进制数据（大端序，16 位整数）
    QByteArray sendHexData = QByteArray::fromHex("0201");  // 固定头 0x02 0x01

    // 写入电压（4 字节）
    sendHexData.append(static_cast<char>((voltage >> 24) & 0xFF));  // 最高字节 (0x00)
    sendHexData.append(static_cast<char>((voltage >> 16) & 0xFF));  // 次高字节 (0x00)
    sendHexData.append(static_cast<char>((voltage >> 8) & 0xFF));   // 次低字节 (0x04)
    sendHexData.append(static_cast<char>(voltage & 0xFF));          // 最低字节 (0xE2)

    // 写入电流（4 字节）
    sendHexData.append(static_cast<char>((current >> 24) & 0xFF));  // 最高字节 (0x00)
    sendHexData.append(static_cast<char>((current >> 16) & 0xFF));  // 次高字节 (0x00)
    sendHexData.append(static_cast<char>((current >> 8) & 0xFF));   // 次低字节 (0x00)
    sendHexData.append(static_cast<char>(current & 0xFF));          // 最低字节 (0x6E)

    quint32 randomNumber = QRandomGenerator::global()->generate();
    sendHexData.append(reinterpret_cast<const char*>(&randomNumber), sizeof(randomNumber));//随机数

    sendHexData += QByteArray::fromHex("0a0d");  // 结束符 \r\n

    // 发送数据
    int a = serial->write(sendHexData);
    if (a < 0) {
        ui->plainTextEdit_revmes->appendPlainText("\r\n发送失败，请检查");
    } else {
        ui->plainTextEdit_revmes->appendPlainText("发送（Hex）: " + sendHexData.toHex());
    }


    /*QByteArray sendmessage;
    QString str_rev1;

    QString NowV = ui->plainTextEdit_NowV->toPlainText();
    QString BeyP = ui->plainTextEdit_BeyProt->toPlainText();
    QString Comx = NowV + "V" + BeyP +"A";

    sendmessage = Comx.toLocal8Bit();

    //sendmessage = ui->plainTextEdit_OutV->toPlainText().toLocal8Bit().data();

    int a = serial->write(sendmessage.toHex());
    if(a < 0){
        ui->plainTextEdit_revmes->appendPlainText("\r\n发送失败，请检查");
    }
    ui->plainTextEdit_revmes->appendPlainText(sendmessage.toHex());*/
}

//发送固定校验
void MainWindow::sendFixedData()
{
    if(serial->isOpen()) {
        quint32 randomNumber = QRandomGenerator::global()->generate();
        QByteArray sendData = QByteArray::fromHex("0201FFFFFFFFFFFFFFFF");
        sendData.append(reinterpret_cast<const char*>(&randomNumber), sizeof(randomNumber));
        sendData.append(QByteArray::fromHex("0a0d"));
        serial->write(sendData);

        QString str_rev1;
        QDateTime nowtime = QDateTime::currentDateTime();
        str_rev1 = "[" + nowtime.toString("yyyy-MM-dd hh:mm:ss") + "] 发->";
        str_rev1 += sendData.toHex().toUpper();

        ui->textEdit_send->append(str_rev1);


        QString status;
        float nowV = ui->plainTextEdit_NowV->toPlainText().toFloat();
        float nowA = ui->plainTextEdit_NowA->toPlainText().toFloat();
        float outV = m_isEditing ? m_currentOutV : ui->plainTextEdit_OutV->toPlainText().toFloat();
        float beyprot = m_isEditing ? m_currentBeyP : ui->plainTextEdit_BeyProt->toPlainText().toFloat();

        if(outV + 0.5 < nowV) {
            status = "过压";
        }
        else if(beyprot < nowA) {
            status = "过流";
        }
        else{
            status = "正常";
        }

        ui->label_2->setText(status);
        ui->label_2->setStyleSheet(QString("background-color: %1; font-size:40px")
                                         .arg(status == "正常" ? "white" :
                                              status == "掉线" ? "red" : "yellow"));
        }

}

//急停发送
void MainWindow::on_pushButton_Stop_clicked()
{
     if(serial->isOpen()) {
         QByteArray sendData = QByteArray::fromHex("02010000000000000000000000000a0d");
         serial->write(sendData);
         ui->plainTextEdit_revmes->appendPlainText("急停发送（Hex）: " + sendData.toHex());
     }
}

void MainWindow::onTextEditChanged()
{
    m_isEditing = true;
}
