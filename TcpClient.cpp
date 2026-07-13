#include "TcpClient.h"
#include "Chat_Client.h"
#include "Packet.h"
#include <QFileDialog>
#include <QBuffer>
TcpClient::TcpClient(QObject *parent)
	: QObject(parent)
{
	m_socket = new QTcpSocket(this);

	connect(m_socket, &QTcpSocket::connected, this, &TcpClient::OnConnected);
	connect(m_socket, &QTcpSocket::disconnected, this, &TcpClient::OnDisconnected);
	connect(m_socket, &QTcpSocket::readyRead, this, &TcpClient::OnReadyRead);
	connect(m_socket, &QTcpSocket::errorOccurred,this, &TcpClient::OnErrorOccurred);
}

TcpClient::~TcpClient()
{}

void TcpClient::ConnectToServer(const QString & ipAddress, quint16 port)
{
	m_socket->connectToHost(ipAddress, port);
}

void TcpClient::DisconnectFromServer()
{
	m_socket->disconnectFromHost();
}

void TcpClient::SendMessage(const QString& message)
{
	if (!IsConnected())
	{
		emit ErrorOccurred("Not connected to the server.");
		return;
	}

	QByteArray payload = message.toUtf8();

	QByteArray packet = BuildPacket(PacketType::ChatMessage, payload);

	m_socket->write(packet);
}

QByteArray TcpClient::BuildPacket(PacketType type,
	const QByteArray& payload)
{
	QByteArray packet;

	QDataStream out(&packet, QIODevice::WriteOnly);

	out.setVersion(QDataStream::Qt_6_5);

	qint64 packetSize =
		sizeof(quint16) + payload.size();

	out << packetSize;

	out << static_cast<quint16>(type);

	out.writeRawData(payload.constData(),
		payload.size());

	return packet;
}

bool TcpClient::IsConnected() const
{
	return m_socket &&
		m_socket->state() == QAbstractSocket::ConnectedState;
}

void TcpClient::SendFile(const QString& fileName)
{
	if (!IsConnected())
	{
		emit ErrorOccurred("Not connected to the server.");
		return;
	}

	/*QByteArray payload;

	QDataStream stream(&payload, QIODevice::WriteOnly);
	stream.setVersion(QDataStream::Qt_6_5);

	stream << fileName;
	stream << fileSize;

	QByteArray packet =	BuildPacket(PacketType::FileStart, payload);

	m_socket->write(packet);*/

	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly))
	{
		emit ErrorOccurred("Unable to open file."); 
		return;
	}  
	QFileInfo info(file);


	//------------------------------------// Send FileStart//------------------------------------
	 QByteArray startPayload;  
	 QDataStream startStream(&startPayload, 
		 QIODevice::WriteOnly);   
	 
	 startStream.setVersion(QDataStream::Qt_6_5);  
	 startStream << info.fileName();  
	 startStream << file.size(); 

	 m_socket->write(BuildPacket(PacketType::FileStart, 
		 startPayload));

	 //------------------------------------// Send File Chunks//------------------------------------
	 constexpr qint64 ChunkSize = 64 * 1024;
	 while (!file.atEnd())
	 {
		 QByteArray chunk = file.read(ChunkSize);
		 m_socket->write(BuildPacket(PacketType::FileChunk, chunk));
	 }

	 //------------------------------------// Send FileEnd//------------------------------------
	 m_socket->write(BuildPacket(PacketType::FileEnd, QByteArray()));
	 file.close();
}

void TcpClient::processBuffer(ClientSession& session)
{
	Packet packet;

	while (extractPacket(session, packet))
	{
		processPacket(session, packet);
	}
}

bool TcpClient::extractPacket(ClientSession& session, Packet& packet)
{
	constexpr qint64 HeaderSize = sizeof(qint64) + sizeof(quint16);

	// Need at least the packet length.
	if (session.receiveBuffer.size() < sizeof(qint64))
		return false;

	QBuffer buffer(&session.receiveBuffer);
	buffer.open(QIODevice::ReadOnly);

	QDataStream stream(&buffer);
	stream.setVersion(QDataStream::Qt_6_5);

	qint64 packetSize = 0;

	stream >> packetSize;

	// Invalid packet.
	if (packetSize < sizeof(quint16))
		return false;

	// Wait until the complete packet arrives.
	if (session.receiveBuffer.size() < sizeof(qint64) + packetSize)
		return false;

	quint16 type;

	stream >> type;

	packet.type = static_cast<PacketType>(type);

	const qint64 payloadSize = packetSize - sizeof(quint16);

	packet.payload.resize(payloadSize);

	if (payloadSize > 0)
	{
		stream.readRawData(packet.payload.data(),
			payloadSize);
	}

	// Remove the processed packet from the buffer.
	session.receiveBuffer.remove(0,
		sizeof(qint64) + packetSize);

	return true;
}

void TcpClient::processPacket(ClientSession& session, const Packet& packet)
{
	switch (packet.type)
	{
	case PacketType::ChatMessage:
	{
		QString message = QString::fromUtf8(packet.payload);

		emit MessageReceived(message);

		//QByteArray outPacket = BuildPacket(PacketType::ChatMessage, packet.payload);

		//broadcastPacket(outPacket, session.socket);

		break;
	}

	case PacketType::FileStart:
	{
		processFileStart(session, packet.payload);
		break;
	}
	case PacketType::FileChunk:
	{
		processFileChunk(session, packet.payload);
		break;
	}
	case PacketType::FileEnd:
	{
		processFileEnd(session);
		break;
	}
	}
}

void TcpClient::processFileStart(ClientSession& session, const QByteArray& payload)
{
	QDataStream stream(payload);
	stream.setVersion(QDataStream::Qt_6_5);

	stream >> session.transfer.fileName;
	stream >> session.transfer.fileSize;

	session.transfer.receivedBytes = 0;
	session.transfer.active = true;

	QString folder = QCoreApplication::applicationDirPath() + "/ReceivedFiles";

	QDir().mkpath(folder);

	QString fullPath =
		folder + "/" + session.transfer.fileName;

	session.transfer.file = new QFile(fullPath);

	if (!session.transfer.file->open(QIODevice::WriteOnly))
	{
		emit MessageReceived(
			"Unable to create file : " + fullPath);

		delete session.transfer.file;
		session.transfer.file = nullptr;
		session.transfer.active = false;

		return;
	}

	emit MessageReceived(
		QString("Receiving file : %1 (%2 bytes)")
		.arg(session.transfer.fileName)
		.arg(session.transfer.fileSize));
}

void TcpClient::processFileChunk(ClientSession& session, const QByteArray& payload)
{
	// Is a file transfer active?
	if (!session.transfer.active)
	{
		emit MessageReceived("Received FileChunk without FileStart.");
		return;
	}

	// Is the file valid?
	if (!session.transfer.file)
	{
		emit MessageReceived("File handle is null.");
		return;
	}

	// Write the received bytes
	qint64 written = session.transfer.file->write(payload);

	if (written == -1)
	{
		emit MessageReceived("Failed to write file data.");
		return;
	}

	session.transfer.receivedBytes += written;

	emit MessageReceived(
		QString("Received %1 / %2 bytes")
		.arg(session.transfer.receivedBytes)
		.arg(session.transfer.fileSize));
}

void TcpClient::processFileEnd(ClientSession& session)
{
	if (!session.transfer.active)
		return;

	if (session.transfer.file)
	{
		if (session.transfer.file->isOpen())
			session.transfer.file->close();

		delete session.transfer.file;
		session.transfer.file = nullptr;
	}

	emit MessageReceived(
		QString("File received successfully : %1")
		.arg(session.transfer.fileName));

	session.transfer.fileName.clear();
	session.transfer.fullPath.clear();
	session.transfer.fileSize = 0;
	session.transfer.receivedBytes = 0;
	session.transfer.active = false;
}

void TcpClient::OnConnected()
{
	emit Connected();
}
void TcpClient::OnDisconnected()
{
	emit Disconnected();
}







void TcpClient::OnReadyRead()
{
	//QByteArray data = m_socket->readAll();

	//QString message = QString::fromUtf8(data);

	//emit MessageReceived(message);

	ClientSession session ;
	session.receiveBuffer.append(m_socket->readAll());
	processBuffer(session);
}

void TcpClient::OnErrorOccurred(/*QAbstractSocket::SocketError */)
{
	emit ErrorOccurred(m_socket->errorString());
}

