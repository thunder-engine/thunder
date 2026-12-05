#ifndef DEFAULTFILEHANDLER_H
#define DEFAULTFILEHANDLER_H

#include <file.h>
#include <log.h>

#include <stdio.h>
#include <filesystem>

class DefaultFileHandler : public FileHandler {
public:
    void clearSearchPaths() {
        m_searchPath.clear();
    }

    bool mount(const char *path, bool writable = false) override {
        A_UNUSED(writable);
        m_searchPath.push_back(path);
        if(path && path[0] != '\0') {
            return std::filesystem::is_regular_file(std::filesystem::path(path) / "index");
        }
        return exists("index");
    }

    void unmount(const char *path) override {
        m_searchPath.remove(path);
    }

protected:
    StringList list(const char *path, bool recursive) override {
        StringList result;

        if(recursive) {
            for(const auto &entry : std::filesystem::recursive_directory_iterator(path)) {
                result.push_back(TString(entry.path().string()).replace('\\', '/'));
            }
        } else {
            for(const auto &entry : std::filesystem::directory_iterator(path)) {
                result.push_back(TString(entry.path().string()).replace('\\', '/'));
            }
        }

        return result;
    }

    bool mkDir(const char *path) override {
        return std::filesystem::create_directory(path);
    }

    bool mkPath(const char *path) override {
        return std::filesystem::create_directories(path);
    }

    bool remove(const char *path) override {
        try {
            if(isDir(path)) {
                return std::filesystem::remove_all(path);
            } else {
                return std::filesystem::remove(path);
            }
        } catch (const std::filesystem::filesystem_error &) {
            return false;
        }
        return true;
    }

    bool rename(const char *origin, const char *target) override {
        try {
            std::filesystem::rename(origin, target);
        } catch (const std::filesystem::filesystem_error &) {
            return false;
        }
        return true;
    }

    bool copy(const char *origin, const char *target) override {
        try {
            std::filesystem::copy(origin, target);
        } catch (const std::filesystem::filesystem_error &) {
            return false;
        }
        return true;
    }

    bool exists(const char *path) override {
        bool result = std::filesystem::exists(path);
        if(!result) {
            for(auto &it : m_searchPath) {
                if(std::filesystem::exists((it + "/" + path).data())) {
                    return true;
                }
            }
        }
        return result;
    }

    bool isDir(const char *path) override {
        bool result = std::filesystem::is_directory(path);
        if(!result) {
            for(auto &it : m_searchPath) {
                if(std::filesystem::is_directory((it + "/" + path).data())) {
                    return true;
                }
            }
        }
        return result;
    }

    bool isFile(const char *path) override {
        bool result = std::filesystem::is_regular_file(path);
        if(!result) {
            for(auto &it : m_searchPath) {
                if(std::filesystem::is_regular_file((it + "/" + path).data())) {
                    return true;
                }
            }
        }
        return result;
    }

    int close(int *handle) override {
        return ::fclose(reinterpret_cast<FILE *>(handle));
    }

    size_t seek(int *handle, uint64_t origin) override {
        return ::fseek(reinterpret_cast<FILE *>(handle), origin, SEEK_SET);
    }

    int *open(const char *path, int mode) override {
        TString s;
        if(mode & File::Read) {
            s += 'r';
        }

        if(mode & File::Write) {
            s += 'w';
        }

        if(mode & File::Append) {
            s += 'a';
        }

        s += 'b';

        FILE *fp = ::fopen(path, s.data());
        if(fp == nullptr) {
            for(auto &it : m_searchPath) {
                fp = ::fopen((it + "/" + path).data(), s.data());
                if(fp) {
                    return reinterpret_cast<int *>(fp);
                }
            }

            aWarning() << "[DefaultFileHandler] Can't open file" << path;
        }

        return reinterpret_cast<int *>(fp);
    }

    size_t read(void *ptr, size_t size, size_t count, int *handle) override {
        return ::fread(ptr, size, count, reinterpret_cast<FILE *>(handle));
    }

    size_t write(const void *ptr, size_t size, size_t count, int *handle) override {
       return ::fwrite(ptr, size, count, reinterpret_cast<FILE *>(handle));
    }

    size_t size(int *handle) override {
        ::fseek(reinterpret_cast<FILE *>(handle), 0, SEEK_END);
        size_t size = ::ftell(reinterpret_cast<FILE *>(handle));
        ::fseek(reinterpret_cast<FILE *>(handle), 0, SEEK_SET);

        return size;
    }

    size_t tell(int *handle) override {
        return ::ftell(reinterpret_cast<FILE *>(handle));
    }

protected:
    StringList m_searchPath;

};

#endif // DEFAULTFILEHANDLER_H
