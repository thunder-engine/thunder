/*
    This file is part of Thunder Next.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include "tcpsocket.h"

#include "networkaddress.h"

#include <openssl/ssl.h>
#include <openssl/err.h>

#ifdef PLATFORM_WINDOWS
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <netdb.h>
#include <fcntl.h>
#endif

#include <log.h>

/*!
    \class TcpSocket
    \brief The TcpSocket class provides a TCP network socket.
    \since Next 1.0
    \inmodule Network

    TcpSocket provides a TCP socket for network communication.
    It supports optional SSL/TLS encryption.

    \sa Socket, UdpSocket
 */
/*!
    Constructs a TCP socket.
    If \a ssl is true, SSL/TLS encryption is enabled for the socket.
 */
TcpSocket::TcpSocket(bool ssl) :
        Socket(),
        m_ssl(nullptr) {

    m_socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    // Check if socket creation failed.
    if(m_socket == -1) {
        m_socket = 0; // Mark as invalid.
        return;
    }

    if(ssl) {
        static SSL_CTX *ctx = nullptr;
        if(ctx == nullptr) {
            SSL_library_init();
            SSLeay_add_ssl_algorithms();
            SSL_load_error_strings();

            const SSL_METHOD *method = TLS_client_method();
            ctx = SSL_CTX_new(method);
        }

        m_ssl = SSL_new(ctx);
        if(m_ssl) {
            SSL_set_fd(m_ssl, m_socket);
        }
    }
}

/*!
    Destroys the TCP socket and shuts down the SSL connection if active.
 */
TcpSocket::~TcpSocket() {
    if(m_ssl) {
        SSL_shutdown(m_ssl);
        SSL_free(m_ssl);
        m_ssl = nullptr;
    }
}

/*!
    Connects the socket to the specified \a address.
    Returns true if the connection was established successfully; otherwise returns false.
 */
bool TcpSocket::connect(const NetworkAddress &address) {
    // Check if socket is valid.
    if(m_socket == 0) {
        return false;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = address.toIPv4Address();
    addr.sin_port = htons(address.port());

    bool result = ::connect(m_socket, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) == 0;
    if(result && m_ssl) {
        int err = SSL_connect(m_ssl);
        if(err <= 0) {
            aDebug() << "Error creating SSL connection:" << ERR_error_string(err, 0);
            // SSL handshake failed: return false to indicate connection failure.
            return false;
        }
    }

    return result;
}

/*!
    Disconnects the socket.
 */
void TcpSocket::disconnect() {
    close();
}

/*!
    Reads data from the socket into the \a data byte array.
    Returns the number of bytes read, or 0 on error.
 */
uint64_t TcpSocket::read(ByteArray &data) {
    // Check if socket is valid.
    if(m_socket == 0) {
        return 0;
    }

    int result;
    if(m_ssl) {
        result = SSL_read(m_ssl, reinterpret_cast<char *>(data.data()), data.size());
    } else {
        result = ::recv(m_socket, reinterpret_cast<char *>(data.data()), data.size(), 0);
    }

    // Return 0 on error instead of -1 cast to uint64_t.
    return (result < 0) ? 0 : static_cast<uint64_t>(result);
}

/*!
    Writes the \a data byte array to the socket.
    Returns the number of bytes written, or 0 on error.
 */
uint64_t TcpSocket::write(const ByteArray &data) {
    // Check if socket is valid.
    if(m_socket == 0) {
        return 0;
    }

    int result;
    if(m_ssl) {
        result = SSL_write(m_ssl, reinterpret_cast<const char *>(data.data()), data.size());
    } else {
        result = ::send(m_socket, reinterpret_cast<const char *>(data.data()), data.size(), 0);
    }

    // Return 0 on error instead of -1 cast to uint64_t.
    return (result < 0) ? 0 : static_cast<uint64_t>(result);
}
