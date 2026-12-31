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

#include "webrequest.h"

#include "tcpsocket.h"

#include <cstdint>

enum State {
    Initial = 0,
    Connecting,
    SendingHeader,
    ReadingCode,
    ReadingHeader,
    ReadingContent,
    Done,
    Error
};

/*!
    \class WebRequest
    \brief The WebRequest class provides a mechanism to send HTTP requests.
    \inmodule Network

    The WebRequest class provides a mechanism to send HTTP requests (e.g., GET requests) and handle the server's response.
    It manages the connection, sends headers, and processes the response, including handling HTTP status codes, headers, and content.
    This class supports both regular HTTP and HTTPS protocols.
*/

/*!
    Constructs a web request.
 */
WebRequest::WebRequest() :
        m_socket(nullptr),
        m_downloadTotal(0),
        m_downloadCurrent(0),
        m_code(0),
        m_state(State::Initial) {

    m_sub.resize(1024);

}

/*!
    Destroys the web request and closes the connection.
 */
WebRequest::~WebRequest() {
    delete m_socket;
}
/*!
    Compares WebRequest with \a right object for equality based on their headers.
    Returns true if requests are equal; otherwise returns false.
*/
bool WebRequest::operator== (const WebRequest &right) const {
    return m_fields == right.m_fields;
}
/*!
    Returns the HTTP status code from the server response.
*/
int WebRequest::errorCode() const {
    return m_code;
}
/*!
     Checks if the HTTP request has been completed (i.e., response fully received or some error happened).
    Returns true if the request is complete; otherwise returns false.
*/
bool WebRequest::isDone() {
    if(m_state >= State::Done) {
        return true;
    } else {
        readAnswer();
    }
    return false;
}
/*!
    Returns the content of the response as a String
*/
TString WebRequest::text() const {
    std::string result;
    std::copy(m_content.begin(), m_content.end(), std::back_inserter(result));
    return result;
}
/*!
     Returns the raw response data as a pointer to a uint8_t array.
*/
const uint8_t *WebRequest::data() const {
    return m_content.data();
}
/*!
    Returns the number of bytes downloaded so far in the response.
*/
int WebRequest::downloadedBytes() const {
    return m_downloadCurrent;
}
/*!
    Returns the progress of the download as a percentage of the total content size as a float between 0.0f and 1.0f.
*/
float WebRequest::downloadProgress() {
    if(m_downloadTotal != 0) {
        return static_cast<float>(m_downloadCurrent) / static_cast<float>(m_downloadTotal);
    }
    return 0.0f;
}
/*!
    Sends the HTTP request by constructing the appropriate headers, establishing a socket connection, and writing the request to the server.
*/
void WebRequest::send() {
    Url url(m_url);
    TString host(url.host());
    TString scheme(url.scheme());
    TString path(url.filePath());
    TString headerData(m_operation + " " + (path.isEmpty() ? "/" : path) + " HTTP/1.1\r\n");

    headerData += TString("Host: ") + host + "\r\n";
    headerData += "Connection: keep-alive\r\n";

    for(auto &it : m_header) {
        headerData += it.first + ": " + it.second + "\r\n";
    }

    headerData += "\r\n";

    bool useSSL = false;
    int port = 80;
    if(scheme == "https") {
        port = 443;
        useSSL = true;
    }

    if(m_socket) {
        delete m_socket;
    }
    m_socket = new TcpSocket(useSSL);

    m_state = State::Connecting;
    if(m_socket->connect(NetworkAddress(host, port))) {
        // Prepare HTTP request
        m_state = State::SendingHeader;
        ByteArray data(headerData.toStdString().begin(), headerData.toStdString().end());
        // Retry writing until all data is sent or error occurs
        size_t sent = 0;
        while(sent < data.size()) {
            size_t written = m_socket->write(ByteArray(data.begin() + sent, data.end()));
            if(written == 0) {
                break; // Error or connection closed
            }
            sent += written;
        }
        if(sent == data.size()) {
            m_content.clear();

            m_state = State::ReadingCode;
            readAnswer();
        } else {
            m_state = State::Error;
        }
    } else {
        m_state = State::Error;
    }
}
/*!
    Creates a WebRequest object configured for a GET request with the specified \a url.
*/
WebRequest *WebRequest::get(const TString &url) {
    WebRequest *result = new WebRequest();
    result->m_url = url;
    result->m_operation = "GET";

    return result;
}
/*!
    Adds a custom header to the request.
    Each field must contain \a key as a header field name and \a value.
*/
void WebRequest::setHeader(const TString &key, const TString &value) {
    m_header.push_back(std::make_pair(key, value));
}
/*!
    Reads the server's response, handling the status code, headers, and content.
    This function processes the response in chunks and updates the internal state accordingly.
*/
void WebRequest::readAnswer() {
    if(!m_socket) {
        return;
    }
    if(m_socket->isDataAvailable()) {
        uint64_t size = m_socket->read(m_sub);
        if(size > 0) {
            for(uint64_t i = 0; i < size; i++) {
                switch(m_state) {
                case State::ReadingCode: {
                    if(m_sub[i] == ' ') {
                        i++;
                        TString code;
                        while(i < size && m_sub[i] != ' ') {
                            code.append(m_sub[i], 1);
                            i++;
                        }
                        if(i >= size) {
                            // Status line split across reads: wait for more data.
                            i--;
                            break;
                        }
                        while(i < size && m_sub[i] != '\n') {
                            i++;
                        }
                        char *end;
                        m_code = strtol(code.data(), &end, 10);
                        m_state = State::ReadingHeader;
                    }
                } break;
                case State::ReadingHeader: {
                    TString key;
                    TString value;
                    bool readKey = true;
                    bool headerDone = false;
                    while(i < size) {
                        if(m_sub[i] != '\r') {
                            if(readKey) {
                                if(m_sub[i] != ':') {
                                    key.append(m_sub[i], 1);
                                } else {
                                    i++;
                                    readKey = false;
                                }
                            } else {
                                value.append(m_sub[i], 1);
                            }
                        } else {
                            i++;
                            headerDone = true;
                            break;
                        }
                        i++;
                    }
                    if(!headerDone) {
                        // Header line split across reads: wait for more data.
                        i--;
                        break;
                    }

                    if(!key.isEmpty() && !value.isEmpty()) {
                        m_fields[key] = value;
                    } else {
                        auto it = m_fields.find("Content-Length");
                        if(it != m_fields.end()) {
                            m_downloadTotal = it->second.toLong();
                            if(m_downloadTotal < 0) {
                                m_downloadTotal = 0;
                            }
                            // Guard against absurd Content-Length values (OOM protection).
                            if(m_downloadTotal > 64 * 1024 * 1024) {
                                m_state = State::Error;
                                return;
                            }
                            m_content.resize(m_downloadTotal);
                        }
                        m_state = State::ReadingContent;
                    }
                } break;
                case State::ReadingContent: {
                    size_t count = size - i;
                    // Never write past the end of m_content.
                    if(m_downloadCurrent + count > m_content.size()) {
                        count = m_content.size() - m_downloadCurrent;
                    }
                    memcpy(&m_content[m_downloadCurrent], &m_sub[i], count);
                    m_downloadCurrent += count;
                    if(m_content.size() == m_downloadCurrent) {
                        m_state = State::Done;
                    }
                    return;
                }
                default: break;
                }
            }
        } else {
            m_state = State::Done;
        }
    }
}
