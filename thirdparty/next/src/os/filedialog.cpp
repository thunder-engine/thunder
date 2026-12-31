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

#include "os/filedialog.h"

#include <string>
#include <vector>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>

namespace fs = std::filesystem;

class FileDialogPrivate {
public:
    FileDialogPrivate() :
        m_mode(FileDialog::OpenFile),
        m_showHidden(false) {

    }

    ~FileDialogPrivate() = default;

    bool exec();

private:
    friend class FileDialog;

    struct Filter {
        TString name;
        StringList extensions;
    };

#ifdef _WIN32
    bool execWindows();
    bool execWindowsFile();
    bool execWindowsDirectory();
#endif

#ifdef __APPLE__
    bool execMacOS();
#endif

#ifdef __linux__
    bool execLinux();
#endif

    // Helper method to ensure file has extension
    TString ensureExtension(const TString& filename, const Filter &filter) const;

    std::vector<Filter> m_filters;
    TString m_windowTitle;
    TString m_initialDir;
    StringList m_selectedFiles;

    FileDialog::Mode m_mode;

    bool m_showHidden;

};

bool FileDialogPrivate::exec() {
    m_selectedFiles.clear();

#ifdef _WIN32
    return execWindows();
#elif __APPLE__
    return execMacOS();
#elif __linux__
    return execLinux();
#else
#error "Unsupported platform"
#endif
}

TString FileDialogPrivate::ensureExtension(const TString& filename, const Filter& filter) const {
    if(filename.isEmpty() || filter.extensions.empty()) {
        return filename;
    }

    fs::path path(filename.toStdString());
    bool hasExtension = path.has_extension();

    if(!hasExtension) {
        TString ext = filter.extensions.front();
        if(!ext.isEmpty()) {
            // Remove '*' if present at the beginning
            if(ext.front() == '*') {
                ext = ext.mid(1, ext.length() - 1);
            }
            // Add dot if not present
            if(!ext.isEmpty() && ext.front() != '.') {
                ext = TString(".") + ext;
            }
            return filename + ext;
        }
    }

    return filename;
}

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "User32.lib")
#pragma comment(lib, "Ole32.lib")

bool FileDialogPrivate::execWindows() {
    if(m_mode == FileDialog::OpenDirectory) {
        return execWindowsDirectory();
    }
    return execWindowsFile();
}

bool FileDialogPrivate::execWindowsFile() {
    TString filterStr;
    for(const auto &f : m_filters) {
        filterStr += f.name + '\0';

        TString patterns;
        for(const auto &ext : f.extensions) {
            if(!patterns.isEmpty()) {
                patterns += ";";
            }
            patterns += ext;
        }
        if(patterns.isEmpty()) {
            patterns = "*.*";
        }
        filterStr += patterns + '\0';
    }
    if(m_filters.empty()) {
        filterStr = "All Files\0*.*\0";
    }

    OPENFILENAMEA ofn = {};
    // Use larger buffer to handle long paths (MAX_PATH + extra for multi-select)
    char fileName[MAX_PATH * 4] = {};

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = sizeof(fileName);
    ofn.lpstrFilter = filterStr.data();
    ofn.nFilterIndex = 1;
    TString initialDir = m_initialDir;
    initialDir.replace('/', '\\');
    ofn.lpstrInitialDir = initialDir.isEmpty() ? nullptr : initialDir.data();
    ofn.lpstrTitle = m_windowTitle.isEmpty() ? nullptr : m_windowTitle.data();

    DWORD flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if(m_mode == FileDialog::SaveFile) {
        flags |= OFN_OVERWRITEPROMPT;
    } else {
        flags |= OFN_FILEMUSTEXIST;
    }

    if(m_mode == FileDialog::OpenFiles) {
        flags |= OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    }

    ofn.Flags = flags;

    BOOL result;
    if(m_mode == FileDialog::SaveFile) {
        result = GetSaveFileNameA(&ofn);
    } else {
        result = GetOpenFileNameA(&ofn);
    }

    if(!result) {
        return false;
    }

    if(m_mode == FileDialog::OpenFiles && (ofn.Flags & OFN_ALLOWMULTISELECT)) {
        char* ptr = fileName;
        fs::path baseDir(ptr);
        ptr += strlen(ptr) + 1;

        if(*ptr == '\0') {
            m_selectedFiles.push_back(TString(baseDir.string()));
        } else {
            while (*ptr != '\0') {
                m_selectedFiles.push_back(TString((baseDir / fs::path(ptr)).string()));
                ptr += strlen(ptr) + 1;
            }
        }
    } else {
        TString name(fileName);
        if(m_mode == FileDialog::SaveFile && ofn.nFileExtension == 0) {
            if(ofn.nFilterIndex > 0 && ofn.nFilterIndex <= static_cast<DWORD>(m_filters.size())) {
                const auto &selectedFilter = m_filters[ofn.nFilterIndex - 1];
                name = ensureExtension(name, selectedFilter);
            }
        }
        m_selectedFiles.push_back(name);
    }

    return true;
}

bool FileDialogPrivate::execWindowsDirectory() {
    BROWSEINFOA bi = {};
    char path[MAX_PATH] = {};

    bi.hwndOwner = GetActiveWindow();
    bi.pszDisplayName = path;
    bi.lpszTitle = m_windowTitle.isEmpty() ? "Select Directory" : m_windowTitle.data();
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lpfn = nullptr;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (pidl != nullptr) {
        if (SHGetPathFromIDListA(pidl, path)) {
            m_selectedFiles.push_back(TString(path));
            CoTaskMemFree(pidl);
            return true;
        }
        CoTaskMemFree(pidl);
    }
    return false;
}
#endif // _WIN32

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <ApplicationServices/ApplicationServices.h>
#include <objc/objc.h>
#include <objc/objc-runtime.h>

bool FileDialogPrivate::execMacOS() {
    Class panelClass;
    id panel;

    // Определяем типы для каста objc_msgSend под разные сигнатуры
    typedef id (*msgSendClass)(Class, SEL);
    typedef id (*msgSendClassChar)(Class, SEL, const char*);

    typedef id (*msgSendId)(id, SEL);
    typedef id (*msgSendIdId)(id, SEL, id);
    typedef id (*msgSendIdChar)(id, SEL, const char*);
    typedef void (*msgSendIdBool)(id, SEL, bool);
    typedef long (*msgSendIdReturnsInt)(id, SEL);
    typedef unsigned long (*msgSendIdReturnsUInt)(id, SEL);
    typedef id (*msgSendIdUInt)(id, SEL, unsigned long);
    typedef const char* (*msgSendIdReturnsChar)(id, SEL);

    // Store selected filter index for extension handling
    int selectedFilterIndex = -1;

    if(m_mode == FileDialog::SaveFile) {
        panelClass = objc_getClass("NSSavePanel");
        panel = ((msgSendClass)objc_msgSend)(panelClass, sel_getUid("savePanel"));
    } else if(m_mode == FileDialog::OpenDirectory) {
        panelClass = objc_getClass("NSOpenPanel");
        panel = ((msgSendClass)objc_msgSend)(panelClass, sel_getUid("openPanel"));
        ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setCanChooseDirectories:"), YES);
        ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setCanChooseFiles:"), NO);
    } else {
        panelClass = objc_getClass("NSOpenPanel");
        panel = ((msgSendClass)objc_msgSend)(panelClass, sel_getUid("openPanel"));
        ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setCanChooseDirectories:"), NO);
        ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setCanChooseFiles:"), YES);

        if(m_mode == FileDialog::OpenFiles) {
            ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setAllowsMultipleSelection:"), YES);
        }
    }

    if(!m_windowTitle.isEmpty()) {
        id title = ((msgSendIdChar)objc_msgSend)((id)objc_getClass("NSString"), sel_getUid("stringWithUTF8String:"), m_windowTitle.data());
        ((msgSendIdId)objc_msgSend)(panel, sel_getUid("setTitle:"), title);
    }

    if(!m_initialDir.isEmpty()) {
        id path = ((msgSendIdChar)objc_msgSend)((id)objc_getClass("NSString"),
                                                 sel_getUid("stringWithUTF8String:"), m_initialDir.data());
        id url = ((msgSendIdId)objc_msgSend)((id)objc_getClass("NSURL"),
                                              sel_getUid("fileURLWithPath:"), path);
        ((msgSendIdId)objc_msgSend)(panel, sel_getUid("setDirectoryURL:"), url);
    }

    if(!m_filters.empty()) {
        id allowedTypes = ((msgSendClass)objc_msgSend)(objc_getClass("NSMutableArray"), sel_getUid("array"));

        for(const auto& filter : m_filters) {
            for(const auto& ext : filter.extensions) {
                if(!ext.isEmpty()) {
                    std::string extStr = ext.toStdString();
                    if(!extStr.empty() && extStr[0] == '.') {
                        extStr = extStr.substr(1);
                    }
                    id extNSString = ((msgSendIdChar)objc_msgSend)((id)objc_getClass("NSString"),
                                                                    sel_getUid("stringWithUTF8String:"), extStr.c_str());
                    ((msgSendIdId)objc_msgSend)(allowedTypes, sel_getUid("addObject:"), extNSString);
                }
            }
        }

        if(((msgSendIdReturnsUInt)objc_msgSend)(allowedTypes, sel_getUid("count")) > 0) {
            ((msgSendIdId)objc_msgSend)(panel, sel_getUid("setAllowedFileTypes:"), allowedTypes);
        }
    }

    // For save dialog, set extension handling
    if(m_mode == FileDialog::SaveFile) {
        // Allow panel to add extension automatically
        ((msgSendIdBool)objc_msgSend)(panel, sel_getUid("setCanSelectHiddenExtension:"), YES);
    }

    long result = ((msgSendIdReturnsInt)objc_msgSend)(panel, sel_getUid("runModal"));

    if(result == 1) {
        id urls;
        if(m_mode == FileDialog::SaveFile) {
            // For save dialog, get single URL
            id url = ((msgSendId)objc_msgSend)(panel, sel_getUid("URL"));
            if(url) {
                id path = ((msgSendId)objc_msgSend)(url, sel_getUid("path"));
                const char *cpath = ((msgSendIdReturnsChar)objc_msgSend)(path, sel_getUid("UTF8String"));
                TString filename(cpath);

                // Ensure extension for save dialog
                if(m_mode == FileDialog::SaveFile && !m_filters.empty()) {
                    // Try to get selected filter from panel (simplified - use first filter)
                    const auto &selectedFilter = m_filters[0]; // Default to first filter
                    filename = ensureExtension(filename, selectedFilter);
                }

                m_selectedFiles.push_back(filename);
                return true;
            }
            return false;
        } else {
            urls = ((msgSendId)objc_msgSend)(panel, sel_getUid("URLs"));
            long count = ((msgSendIdReturnsUInt)objc_msgSend)(urls, sel_getUid("count"));

            for(long i = 0; i < count; i++) {
                id url = ((msgSendIdUInt)objc_msgSend)(urls, sel_getUid("objectAtIndex:"), i);
                id path = ((msgSendId)objc_msgSend)(url, sel_getUid("path"));
                const char *cpath = ((msgSendIdReturnsChar)objc_msgSend)(path, sel_getUid("UTF8String"));
                m_selectedFiles.push_back(TString(cpath));
            }
            return true;
        }
    }

    return false;
}
#endif // __APPLE__

#ifdef __linux__
#include <gtk/gtk.h>
#include <unistd.h>
#include <cstdlib>

bool FileDialogPrivate::execLinux() {
    static std::once_flag gtkInitFlag;
    std::call_once(gtkInitFlag, []() {
        gtk_init(nullptr, nullptr);
    });

    GtkWidget *dialog;
    GtkFileChooserAction action;
    const char *buttonText;

    switch(m_mode) {
    case FileDialog::SaveFile:
        action = GTK_FILE_CHOOSER_ACTION_SAVE;
        buttonText = "_Save";
        break;
    case FileDialog::OpenDirectory:
        action = GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER;
        buttonText = "_Open";
        break;
    default:
        action = GTK_FILE_CHOOSER_ACTION_OPEN;
        buttonText = "_Open";
        break;
    }

    dialog = gtk_file_chooser_dialog_new(
        m_windowTitle.isEmpty() ? nullptr : m_windowTitle.data(),
        nullptr,
        action,
        "_Cancel", GTK_RESPONSE_CANCEL,
        buttonText, GTK_RESPONSE_ACCEPT,
        nullptr
        );

    if(m_mode == FileDialog::OpenFiles) {
        gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(dialog), TRUE);
    }

    if(!m_initialDir.isEmpty()) {
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), m_initialDir.data());
    }

    // For save dialog, enable overwrite confirmation
    if(m_mode == FileDialog::SaveFile) {
        gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);
    }

    GtkFileFilter *allFilter = nullptr;
    for(const auto &filter : m_filters) {
        GtkFileFilter *gtkFilter = gtk_file_filter_new();
        gtk_file_filter_set_name(gtkFilter, filter.name.data());

        for(const auto &ext : filter.extensions) {
            gtk_file_filter_add_pattern(gtkFilter, ext.data());
        }

        if(filter.extensions.empty()) {
            gtk_file_filter_add_pattern(gtkFilter, "*");
        }

        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), gtkFilter);

        if(filter.name == "All Files" || filter.extensions.empty()) {
            allFilter = gtkFilter;
        }
    }

    if(m_filters.empty()) {
        GtkFileFilter *gtkFilter = gtk_file_filter_new();
        gtk_file_filter_set_name(gtkFilter, "All Files");
        gtk_file_filter_add_pattern(gtkFilter, "*");
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), gtkFilter);
        allFilter = gtkFilter;
    }

    if(allFilter) {
        gtk_file_chooser_set_filter(GTK_FILE_CHOOSER(dialog), allFilter);
    }

    int response = gtk_dialog_run(GTK_DIALOG(dialog));

    if(response == GTK_RESPONSE_ACCEPT) {
        // For save dialog, ensure extension is added
        if(m_mode == FileDialog::SaveFile && !m_filters.empty()) {
            char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
            if(filename) {
                TString name(filename);
                g_free(filename);

                // Get selected filter
                GtkFileFilter *selectedFilter = gtk_file_chooser_get_filter(GTK_FILE_CHOOSER(dialog));
                if(selectedFilter) {
                    // Find the filter in our list by name
                    const char *filterName = gtk_file_filter_get_name(selectedFilter);
                    if(filterName) {
                        TString filterNameStr(filterName);
                        for(const auto& filter : m_filters) {
                            if(filter.name == filterNameStr) {
                                name = ensureExtension(name, filter);
                                break;
                            }
                        }
                    }
                }

                m_selectedFiles.push_back(name);
                gtk_widget_destroy(dialog);
                return true;
            }
        } else {
            GSList *filenames = gtk_file_chooser_get_filenames(GTK_FILE_CHOOSER(dialog));

            for(GSList *iter = filenames; iter != nullptr; iter = iter->next) {
                char *filename = (char*)iter->data;
                m_selectedFiles.push_back(TString(filename));
                g_free(filename);
            }

            g_slist_free(filenames);
            gtk_widget_destroy(dialog);
            return true;
        }
    }

    gtk_widget_destroy(dialog);
    return false;
}
#endif // __linux__

/*!
    \class FileDialog
    \brief The FileDialog class provides a native file dialog.
    \since Next 1.0
    \inmodule OS

    FileDialog provides a platform-independent interface for selecting
    files and directories using native file dialogs.
 */
/*!
    \enum FileDialog::Mode

    This enum defines the modes for the file dialog.

    \value OpenFile Open a single file.
    \value SaveFile Save a file.
    \value OpenDirectory Open a directory.
    \value OpenFiles Open multiple files.
 */
/*!
    Constructs a file dialog.
 */
FileDialog::FileDialog() :
    m_ptr(new FileDialogPrivate) {

}

/*!
    Destroys the file dialog.
 */
FileDialog::~FileDialog() {
    delete m_ptr;
}

FileDialog::FileDialog(FileDialog&&) noexcept = default;
FileDialog& FileDialog::operator=(FileDialog&&) noexcept = default;

/*!
    Sets the dialog \a mode.
 */
void FileDialog::setMode(Mode m) {
    m_ptr->m_mode = m;
}

/*!
    Sets whether to show hidden files in the dialog.
 */
void FileDialog::setShowHidden(bool show) {
    m_ptr->m_showHidden = show;
}

/*!
    Sets the dialog window \a title.
 */
void FileDialog::setWindowTitle(const TString &title) {
    m_ptr->m_windowTitle = title;
}

/*!
    Adds a file filter with the specified \a name and \a extensions.
 */
void FileDialog::addFilter(const TString &name, const StringList &extensions) {
    m_ptr->m_filters.push_back({name, extensions});
}

/*!
    Clears all file filters.
 */
void FileDialog::clearFilters() {
    m_ptr->m_filters.clear();
}

/*!
    Sets the initial \a directory for the dialog.
 */
void FileDialog::setDirectory(const TString &dir) {
    if(fs::exists(dir.toStdString()) && fs::is_directory(dir.toStdString())) {
        m_ptr->m_initialDir = dir;
    }
}

/*!
    Returns the first selected file.
 */
TString FileDialog::getSelectedFile() const {
    return m_ptr->m_selectedFiles.empty() ? TString() : m_ptr->m_selectedFiles.front();
}

/*!
    Returns the list of selected files.
 */
StringList FileDialog::getSelectedFiles() const {
    return m_ptr->m_selectedFiles;
}

/*!
    Executes the file dialog.
    Returns true if the user selected a file or directory; otherwise returns false.
 */
bool FileDialog::exec() {
    return m_ptr->exec();
}
