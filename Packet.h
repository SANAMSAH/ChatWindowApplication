#pragma once

#ifndef PACKET_H
#define PACKET_H

#include <QByteArray>
#include <QString>
#include <QDataStream>

enum class PacketType : quint16
{
    ChatMessage = 1,
    FileStart,
    FileChunk,
    FileEnd
};

struct Packet
{
    PacketType type;
    QByteArray payload;
};

#endif