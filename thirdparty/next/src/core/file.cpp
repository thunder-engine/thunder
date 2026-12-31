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

#include "file.h"

static FileHandler *s_handler = nullptr;

/*!
    \class File
    \brief The File class provides a platform-independent interface for reading and writing files.
    \since Next 1.0
    \inmodule Core

    The File class works with files through the FileHandler interface.
    A handler must be assigned by setHandler() before using the File class.

    \sa FileHandler
 */
/*!
    \enum File::OpenMode

    This enum defines the modes for opening a file.

    \value Read \c Open the file for reading.
    \value Write \c Open the file for writing.
    \value Append \c Open the file for appending at the end.
    \value Text \c Open the file in text mode.
 */
/*!
    Constructs a File object for the file with \a filename.
 */
File::File(const TString &filename) :
        m_fileName(filename),
        m_handle(nullptr) {

}

/*!
    Destroys the file and closes it if it is open.
 */
File::~File() {
    close();
}

/*!
    Returns the file name.
 */
TString File::fileName() const {
    return m_fileName;
}

/*!
    Sets the file \a filename.
 */
void File::setFileName(const TString &filename) {
    m_fileName = filename;
}

/*!
    Opens the file in the specified \a openMode.
    Returns true if the file was opened successfully; otherwise returns false.

    \sa File::OpenMode
 */
bool File::open(int openMode) {
    return (s_handler && (m_handle = s_handler->open(m_fileName.data(), openMode)) != nullptr);
}

/*!
    Returns true if the file exists; otherwise returns false.
 */
bool File::exists() const {
    if(!s_handler) return false;
    return s_handler->exists(m_fileName.data());
}

/*!
    Closes the file.
 */
void File::close() {
    if(m_handle && s_handler) {
        s_handler->close(m_handle);
        m_handle = nullptr;
    }
}

/*!
    Reads up to \a count items of \a size bytes each from the file into the buffer \a ptr.
    Returns the number of items read.
 */
size_t File::read(void *ptr, size_t size, size_t count) const {
    if(!s_handler) return 0;
    return s_handler->read(ptr, size, count, m_handle);
}

/*!
    Reads the entire file content.
    Returns the file content as a ByteArray.
 */
ByteArray File::readAll() const {
    ByteArray result;
    if(!s_handler) return result;

    result.resize(size());
    s_handler->read(result.data(), result.size(), 1, m_handle);

    return result;
}

/*!
    Writes the \a data string to the file.
    Returns the number of bytes written.
 */
size_t File::write(const TString &data) {
    if(!s_handler) return 0;
    return s_handler->write(data.data(), data.size(), 1, m_handle);
}

/*!
    Writes the \a data byte array to the file.
    Returns the number of bytes written.
 */
size_t File::write(const ByteArray &data) {
    if(!s_handler) return 0;
    return s_handler->write(data.data(), data.size(), 1, m_handle);
}

/*!
    Writes \a size bytes from the buffer \a ptr to the file.
    Returns the number of bytes written.
 */
size_t File::write(const char *ptr, size_t size) {
    if(!s_handler) return 0;
    return s_handler->write(ptr, size, 1, m_handle);
}

/*!
    Moves the file position indicator to the \a offset position.
    Returns true if the position was set successfully; otherwise returns false.
 */
bool File::seek(size_t offset) {
    if(!s_handler) return false;
    return s_handler->seek(m_handle, offset) == 0;
}

/*!
    Returns the size of the file in bytes.
 */
size_t File::size() const {
    if(!s_handler) return 0;
    return s_handler->size(m_handle);
}

/*!
    Returns the current position of the file position indicator.
 */
size_t File::pos() const {
    if(!s_handler) return 0;
    return s_handler->tell(m_handle);
}

/*!
    Sets the global \a handler used by the File class.
 */
void File::setHandler(FileHandler *handler) {
    s_handler = handler;
}

/*!
    Returns the global handler used by the File class.
 */
FileHandler *File::handler() {
    return s_handler;
}

/*!
    Mounts the \a path to the virtual file system.
    If \a writable is true the mounted path will be writable.
    Returns true if the path was mounted successfully; otherwise returns false.
 */
bool File::mount(const TString &path, bool writable) {
    return s_handler && s_handler->mount(path.data(), writable);
}

/*!
    Unmounts the \a path from the virtual file system.
 */
void File::unmount(const TString &path) {
    if(s_handler) s_handler->unmount(path.data());
}

/*!
    Returns true if the \a file exists; otherwise returns false.
 */
bool File::exists(const TString &file) {
    if(!s_handler) return false;
    return s_handler->exists(file.data());
}

/*!
    Removes the \a file.
    Returns true if the file was removed successfully; otherwise returns false.
 */
bool File::remove(const TString &file) {
    if(!s_handler) return false;
    return s_handler->remove(file.data());
}

/*!
    Renames the \a origin file to the \a target file.
    Returns true if the file was renamed successfully; otherwise returns false.
 */
bool File::rename(const TString &origin, const TString &target) {
    if(!s_handler) return false;
    return s_handler->rename(origin.data(), target.data());
}

/*!
    Copies the \a origin file to the \a target file.
    Returns true if the file was copied successfully; otherwise returns false.
 */
bool File::copy(const TString &origin, const TString &target) {
    if(!s_handler) return false;
    return s_handler->copy(origin.data(), target.data());
}

/*!
    Creates a directory with the \a path.
    Returns true if the directory was created successfully; otherwise returns false.
 */
bool File::mkDir(const TString &path) {
    if(!s_handler) return false;
    return s_handler->mkDir(path.data());
}

/*!
    Creates a directory tree with the \a path.
    Returns true if the directory tree was created successfully; otherwise returns false.
 */
bool File::mkPath(const TString &path) {
    if(!s_handler) return false;
    return s_handler->mkPath(path.data());
}

/*!
    Returns a list of files and directories in the \a path.
    If \a recursive is true the list will include nested files and directories.
 */
StringList File::list(const TString &path, bool recursive) {
    if(!s_handler) return StringList();
    return s_handler->list(path.data(), recursive);
}

/*!
    Returns true if the \a path is a file; otherwise returns false.
 */
bool File::isFile(const TString &path) {
    if(!s_handler) return false;
    return s_handler->isFile(path.data());
}

/*!
    Returns true if the \a path is a directory; otherwise returns false.
 */
bool File::isDir(const TString &path) {
    if(!s_handler) return false;
    return s_handler->isDir(path.data());
}

/*!
    \class FileHandler
    \brief The FileHandler class defines the interface for file system operations.
    \since Next 1.0
    \inmodule Core

    FileHandler is an abstract interface used by the File class to perform
    file system operations. Implement this interface to provide a custom
    file system backend and assign it with File::setHandler().

    \sa File
 */
/*!
    Virtual destructor.
 */
FileHandler::~FileHandler() {

}
/*!
    Mounts the \a path to the virtual file system.
    If \a writable is true the mounted path will be writable.
    Returns true if the path was mounted successfully; otherwise returns false.
 */
bool FileHandler::mount(const char *path, bool writable) {
    A_UNUSED(path);
    A_UNUSED(writable);
    return false;
}

/*!
    Unmounts the \a path from the virtual file system.
 */
void FileHandler::unmount(const char *path) {
    A_UNUSED(path);
}

/*!
    Returns a list of files and directories in the \a path.
    If \a root is true the list will include nested files and directories.
 */
StringList FileHandler::list(const char *path, bool root) {
    A_UNUSED(path);
    A_UNUSED(root);
    return StringList();
}

/*!
    Creates a directory with the \a path.
    Returns true if the directory was created successfully; otherwise returns false.
 */
bool FileHandler::mkDir(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Creates a directory tree with the \a path.
    Returns true if the directory tree was created successfully; otherwise returns false.
 */
bool FileHandler::mkPath(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Removes the \a path.
    Returns true if the path was removed successfully; otherwise returns false.
 */
bool FileHandler::remove(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Renames the \a origin path to the \a target path.
    Returns true if the path was renamed successfully; otherwise returns false.
 */
bool FileHandler::rename(const char *origin, const char *target) {
    A_UNUSED(origin);
    A_UNUSED(target);
    return false;
}

/*!
    Copies the \a origin path to the \a target path.
    Returns true if the path was copied successfully; otherwise returns false.
 */
bool FileHandler::copy(const char *origin, const char *target) {
    A_UNUSED(origin);
    A_UNUSED(target);
    return false;
}

/*!
    Returns true if the \a path exists; otherwise returns false.
 */
bool FileHandler::exists(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Returns true if the \a path is a directory; otherwise returns false.
 */
bool FileHandler::isDir(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Returns true if the \a path is a file; otherwise returns false.
 */
bool FileHandler::isFile(const char *path) {
    A_UNUSED(path);
    return false;
}

/*!
    Closes the file with the given \a handle.
    Returns 0 on success.
 */
int FileHandler::close(int *handle) {
    A_UNUSED(handle);
    return 0;
}

/*!
    Opens the file with the \a path in the specified \a mode.
    Returns a handle to the opened file or nullptr on failure.
 */
int *FileHandler::open(const char *path, int mode) {
    A_UNUSED(path);
    A_UNUSED(mode);
    return nullptr;
}

/*!
    Moves the file position indicator of the \a handle to the \a origin position.
    Returns 0 on success.
 */
size_t FileHandler::seek(int *handle, uint64_t origin) {
    A_UNUSED(handle);
    A_UNUSED(origin);
    return 0;
}

/*!
    Reads up to \a count items of \a size bytes each from the file with the \a handle into the buffer \a ptr.
    Returns the number of items read.
 */
size_t FileHandler::read(void *ptr, size_t size, size_t count, int *handle) {
    A_UNUSED(ptr);
    A_UNUSED(size);
    A_UNUSED(count);
    A_UNUSED(handle);
    return 0;
}

/*!
    Writes \a count items of \a size bytes each from the buffer \a ptr to the file with the \a handle.
    Returns the number of items written.
 */
size_t FileHandler::write(const void *ptr, size_t size, size_t count, int *handle) {
    A_UNUSED(ptr);
    A_UNUSED(size);
    A_UNUSED(count);
    A_UNUSED(handle);
    return 0;
}

/*!
    Returns the size of the file with the \a handle in bytes.
 */
size_t FileHandler::size(int *handle) {
    A_UNUSED(handle);
    return 0;
}

/*!
    Returns the current position of the file position indicator of the \a handle.
 */
size_t FileHandler::tell(int *handle) {
    A_UNUSED(handle);
    return 0;
}

