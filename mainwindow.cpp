#include "mainwindow.h"
#include "udpchat.h"
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDateTime>
MainWindow::MainWindow(QWidget *parent):QWidget(parent) {
 setWindowTitle(QStringLiteral("UDP-чат — локальная сеть")); resize(760,520);
 auto *root=new QVBoxLayout(this); m_status=new QLabel(QStringLiteral("Запуск сетевого чата…"),this); root->addWidget(m_status);
 auto *body=new QHBoxLayout; m_peers=new QListWidget(this); m_peers->setMinimumWidth(210); body->addWidget(m_peers);
 auto *right=new QVBoxLayout; m_history=new QTextEdit(this); m_history->setReadOnly(true); right->addWidget(m_history,1);
 auto *sendRow=new QHBoxLayout; m_input=new QLineEdit(this); m_input->setPlaceholderText(QStringLiteral("Сообщение…")); auto *send=new QPushButton(QStringLiteral("Отправить"),this); sendRow->addWidget(m_input,1); sendRow->addWidget(send); right->addLayout(sendRow); body->addLayout(right,1); root->addLayout(body,1);
 m_chat=new UdpChat(this);
 connect(m_chat,&UdpChat::peerFound,this,&MainWindow::addPeer);
 connect(m_chat,&UdpChat::messageReceived,this,[this](const QString &,const QString &name,const QString &text){m_history->append(QStringLiteral("[%1] %2: %3").arg(QDateTime::currentDateTime().toString("HH:mm:ss"),name,text));});
 connect(m_chat,&UdpChat::logLine,this,[this](const QString &line){m_status->setText(line);});
 connect(send,&QPushButton::clicked,this,&MainWindow::sendCurrent);
 connect(m_input,&QLineEdit::returnPressed,this,&MainWindow::sendCurrent);
 QString error; if(!m_chat->start(0,&error)){m_status->setText(error);QMessageBox::warning(this,QStringLiteral("Сетевая ошибка"),error);} else m_status->setText(QStringLiteral("Порт чата: %1. Ищем собеседников в локальной сети.").arg(m_chat->chatPort()));
}
void MainWindow::addPeer(const QString &id,const QString &name,const QHostAddress &address,quint16 port) {
 for(auto &p:m_peerData) if(p.id==id){p.address=address;p.port=port;return;}
 m_peerData.append({id,name,address,port}); m_peers->addItem(QStringLiteral("%1 (%2:%3)").arg(name,address.toString()).arg(port));
}
void MainWindow::sendCurrent() {
 const int row=m_peers->currentRow(); if(row<0 || row>=m_peerData.size()){QMessageBox::information(this,QStringLiteral("Чат"),QStringLiteral("Сначала выберите собеседника."));return;}
 QString error; if(!m_chat->sendMessage(m_peerData[row].address,m_peerData[row].port,m_input->text(),&error)){QMessageBox::warning(this,QStringLiteral("Не отправлено"),error);return;} m_input->clear();
}
