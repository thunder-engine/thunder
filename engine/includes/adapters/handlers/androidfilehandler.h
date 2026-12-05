#ifndef ANDROIDFILE_H
#define ANDROIDFILE_H

#include <file.h>
#include <systems/resourcesystem.h>

#include <glfm.h>

class AndroidFileHandler : public FileHandler {
public:
    bool mount(const char *path, bool writable = false) override {
        A_UNUSED(path);
        A_UNUSED(writable);
        AAsset *index = AAssetManager_open(glfmAndroidGetActivity()->assetManager, "index", AASSET_MODE_UNKNOWN);
        if(index) {
            AAsset_close(index);
            return true;
        }
        return false;
    }

    void unmount(const char *path) override {

    }

    StringList list(const char *path, bool root = false) override {
        AAssetDir *dir = AAssetManager_openDir(glfmAndroidGetActivity()->assetManager, path);
        StringList result;
        if(root) {
            result.push_back(path);
        }
        const char *name = nullptr;
        while((name = AAssetDir_getNextFileName(dir)) != nullptr) {
            result.push_back(name);
        }
        AAssetDir_close(dir);
        return result;
    }

    bool mkDir(const char *path) override {
        A_UNUSED(path);
        return false;
    }
	
	bool mkPath(const char *path) override {
        A_UNUSED(path);
        return false;
    }

    bool remove(const char *path) override {
        A_UNUSED(path);
        return false;
    }

    bool rename(const char *origin, const char *target) override {
        A_UNUSED(origin);
        A_UNUSED(target);
        return false;
    }

    bool copy(const char *origin, const char *target) override {
        A_UNUSED(origin);
        A_UNUSED(target);
        return false;
    }

    bool exists(const char *path) override {
        A_UNUSED(path);
        return true;
    }

    bool isDir(const char *path) override {
        AAssetDir *dir = AAssetManager_openDir(glfmAndroidGetActivity()->assetManager, path);
        if(dir) {
            AAssetDir_close(dir);
            return true;
        }
        return false;
    }

    bool isFile(const char *path) override {
        A_UNUSED(path);
        return true;
    }

    int close(int *handle) override {
        AAsset_close(reinterpret_cast<AAsset *>(handle));
        return 0;
    }

    size_t seek(int *handle, uint64_t origin) override {
        return AAsset_seek(reinterpret_cast<AAsset *>(handle), origin, SEEK_SET);
    }

    int *open(const char *path, int) override {
        return reinterpret_cast<int *>(AAssetManager_open(glfmAndroidGetActivity()->assetManager, path, AASSET_MODE_UNKNOWN));
    }

    size_t read(void *ptr, size_t size, size_t, int *handle) override {
        return AAsset_read(reinterpret_cast<AAsset *>(handle), ptr, size);
    }

    size_t write(const void *ptr, size_t size, size_t count, int *handle) override {
        A_UNUSED(ptr);
        A_UNUSED(size);
        A_UNUSED(count);
        A_UNUSED(handle);
       return -1;
    }

    size_t size(int *handle) override {
        return AAsset_getLength(reinterpret_cast<AAsset *>(handle));
    }

    size_t tell(int *handle) override {
        return size(handle) - AAsset_getRemainingLength(reinterpret_cast<AAsset *>(handle));
    }
};

#endif // ANDROIDFILE_H
