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

#include "networkaddress.h"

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

#include <cstring>

/*!
    \class NetworkAddress
    \brief The NetworkAddress class is designed to encapsulate an IPv4 address and a port number.
    \inmodule Network

    The NetworkAddress class provides a way to represent an IP address and its associated port.
    It supports initialization via raw values (IP address in integer format or string format), and provides methods for comparison, conversion, and retrieval of IP address and port information.
*/
/*!
    Default constructor that initializes the address to 0 and port to 0.
*/
NetworkAddress::NetworkAddress() :
        m_address(0),
        m_port(0) {

}
/*!
    Constructor that initializes the NetworkAddress with the provided IP \a address and \a port.
*/
NetworkAddress::NetworkAddress(uint32_t address, uint16_t port) :
        m_address(htonl(address)),
        m_port(port) {

}
/*!
    Constructor that initializes the NetworkAddress using a string representation of the IP \a address (either hostname or numeric IP address) and the specified \a port.
*/
NetworkAddress::NetworkAddress(const TString &address, uint16_t port) :
        m_address(0),
        m_port(port) {

    struct hostent *he = ::gethostbyname(address.data());
    if(he) {
        memcpy(&m_address, he->h_addr, he->h_length);
    } else {
        uint32_t addr = ::inet_addr(address.data());
        // inet_addr returns INADDR_NONE (-1) on error; keep m_address as 0 in that case.
        if(addr != INADDR_NONE) {
            m_address = addr;
        }
    }
}
/*!
    Returns the IP address stored in the NetworkAddress object as a uint32_t value.
*/
uint32_t NetworkAddress::toIPv4Address() const {
    return m_address;
}
/*!
    Returns the port number stored in the NetworkAddress object.
*/
uint16_t NetworkAddress::port() const {
    return m_port;
}
/*!
    Compares a this NetworkAddress with NetworkAddress \a right object.
    Returns true if addresses are equal; otherwise returns false.
*/
bool NetworkAddress::operator==(const NetworkAddress &right) const {
    return m_address == right.m_address && m_port == right.m_port;
}
/*!
    Compares a this NetworkAddress with NetworkAddress \a right object.
    Returns false if addresses are equal; otherwise returns true.
*/
bool NetworkAddress::operator!=(const NetworkAddress &right) const {
    return !(*this == right);
}
/*!
    Compares this NetworkAddress with \a right object to determine if the current object is "less than" the provided object based on the IP address alone.
    Returns true if the address is less than \a right; otherwise returns false.
*/
bool NetworkAddress::operator<(const NetworkAddress &right) const {
    return (m_address < right.m_address);
}
