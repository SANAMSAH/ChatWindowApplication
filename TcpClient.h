#pragma once

#include <QObject>
#include <QTcpSocket>
#include "Packet.h"
#include <QFileDialog>


struct FileTransfer
{
	QFile* file = nullptr;

	QString fileName;
	QString fullPath;

	qint64 fileSize = 0;
	qint64 receivedBytes = 0;

	bool active = false;
};

struct ClientSession
{
	QTcpSocket* socket = nullptr;

	QString userName;
	QByteArray receiveBuffer;
	FileTransfer transfer;
};

class TcpClient  : public QObject
{
	Q_OBJECT

public:
	explicit TcpClient(QObject *parent = nullptr);
	~TcpClient();

	void ConnectToServer(const QString& ipAddress, quint16 port);
	void DisconnectFromServer();
	void SendMessage(const QString& message);
	QByteArray BuildPacket(PacketType type,const QByteArray& payload);
	bool IsConnected() const;
	void SendFile(const QString& fileName);

	void processBuffer(ClientSession& session);
	bool extractPacket(ClientSession& session, Packet& packet);
	void processPacket(ClientSession& session, const Packet& packet);

	void processFileStart(ClientSession& session, const QByteArray& payload);
	void processFileChunk(ClientSession& session, const QByteArray& payload);
	void processFileEnd(ClientSession& session);

signals:
	void Connected();
	void Disconnected();
	void MessageReceived(const QString& message);
	void ErrorOccurred(const QString& error);

private slots:
	void OnConnected();
	void OnDisconnected();
	void OnReadyRead();
	void OnErrorOccurred(/*QAbstractSocket::SocketError*/ );

private:
	QTcpSocket* m_socket;


};

