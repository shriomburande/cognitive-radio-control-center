
#ifndef PACKET_H
#define PACKET_H

#include <QByteArray>
#include <QDataStream>
#include <QtGlobal>

enum class PacketType : quint8
{
    DATA = 1,
    ACK = 2
};

struct RadioPacket
{
    quint32 magic = 0x1234ABCD;

    quint32 messageId = 0;

    quint8 source = 0;
    quint8 destination = 0;

    PacketType type = PacketType::DATA;

    QByteArray payload;

    quint16 crc = 0;

    quint16 calculateCRC() const
    {
        QByteArray data;

        QDataStream stream(
            &data, QIODevice::WriteOnly);

        stream.setByteOrder(
            QDataStream::BigEndian);

        stream << magic
               << messageId
               << source
               << destination
               << quint8(type)
               << payload;

        quint16 result = 0xFFFF;

        for (char byte : data)
        {
            result ^= quint16(quint8(byte)) << 8;

            for (int i = 0; i < 8; i++)
            {
                if (result & 0x8000)
                    result = (result << 1) ^ 0x1021;
                else
                    result <<= 1;
            }
        }

        return result;
    }

    void seal()
    {
        crc = calculateCRC();
    }

    bool isValid() const
    {
        return magic == 0x1234ABCD
               && crc == calculateCRC();
    }
};

#endif
