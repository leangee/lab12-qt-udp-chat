#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QWidget>
#include <QList>
#include <QHostAddress>
class UdpChat; class QListWidget; class QTextEdit; class QLineEdit; class QPushButton; class QLabel;
class MainWindow : public QWidget {
 Q_OBJECT
public: explicit MainWindow(QWidget *parent=nullptr);
private slots: void sendCurrent(); void addPeer(const QString &id,const QString &name,const QHostAddress &address,quint16 port);
private: UdpChat *m_chat=nullptr; QListWidget *m_peers=nullptr; QTextEdit *m_history=nullptr; QLineEdit *m_input=nullptr; QLabel *m_status=nullptr;
 struct Peer { QString id; QString name; QHostAddress address; quint16 port; };
 QList<Peer> m_peerData;
};
#endif
