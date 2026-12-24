#include "xcodebuilder.h"

#include <editor/projectsettings.h>

#include <log.h>
#include <file.h>
#include <url.h>

#include <openssl/evp.h>

namespace {
    const int SHA_DIGEST_LENGTH = 20; // SHA1 produces 20 bytes

    const char *gPlatformName("${platformName}");
    const char *gDeviceFamily("${deviceFamily}");
    const char *gSdkName("${sdkName}");
    const char *gAppIcon("${appIcon}");
    const char *gLaunchImage("${launchImage}");

    const char *gPlatformsPath("${platformsPath}");
    const char *gCachePath("${cachePath}");
#ifdef NDEBUG
    const char *gMode("Release");
#else
    const char *gMode("Debug");
#endif
}

XcodeBuilder::XcodeBuilder() {
    setName("[XcodeBuilder]");

    connect(&m_process, _SIGNAL(finished(int)), this, _SLOT(onBuildFinished(int)));

    m_incPathPref = "\t\t\t\t\t\""; m_incPathSuff = "\","; m_incPathSep = ",\n";
    m_libPathPref = "\t\t\t\t\t\""; m_libPathSuff = "\","; m_libPathSep = ",\n";
    m_libsPref = "\t\t\t\t\t\"-l"; m_libsSuff = "\","; m_libsSep = ",\n";

    m_defPref = TString(5, '\t'); m_defSep = ",\n";

    ProjectSettings *mgr = Editor::project();
    m_defines = {
        TString("COMPANY_NAME=\"%1\"").arg(mgr->projectCompany()),
        TString("PRODUCT_NAME=\"%1\"").arg(mgr->projectName()),
        TString("PRODUCT_VERSION=\"%1\"").arg(mgr->projectVersion())
    };
}

bool XcodeBuilder::buildProject() {
    if(m_outdated && !m_process.isRunning()) {
        m_process.setWorkingDirectory(m_project);

        ProjectSettings *mgr = Editor::project();

        m_values[gPlatformsPath] = mgr->platformsPath();
        m_values[gCachePath] = mgr->cachePath();

        generateProject();

        TString path = mgr->cachePath() + "/" + mgr->currentPlatformName() + "/";

        StringList args;
        args.push_back("clean");
        if(mgr->targetPath().isEmpty()) {
            args.push_back("build");
        } else {
            args.push_back("archive");
        }
        args.push_back("-project");
        args.push_back(mgr->projectName() + ".xcodeproj");
        args.push_back("-scheme");
        if(mgr->targetPath().isEmpty()) {
            args.push_back(mgr->projectName() + "-editor");
            args.push_back("-configuration");
            args.push_back(gMode);

            m_artifact = path + "build/lib" + mgr->projectName() + "-editor.dylib";
        } else {
            args.push_back(mgr->projectName());
            args.push_back("-archivePath");

            m_artifact = path + "build/" + mgr->projectName() + ".xcarchive";
            args.push_back(m_artifact);
        }

        mgr->setArtifacts({ m_artifact });

        m_process.setWorkingDirectory(m_project);

        if(m_process.start("xcodebuild", args) && m_process.waitForStarted()) {
            aInfo() << name() << "Build Project.";
            return m_process.waitForFinished();
        }
    }

    return true;
}

void XcodeBuilder::generateProject() {
    ProjectSettings *mgr = Editor::project();

    m_libPath.clear();
    if(mgr->targetPath().isEmpty()) {
        m_libPath = {
            mgr->sdkPath() + "/macos/arm64/bin/WorldEditor.app/Contents/MacOS",
            mgr->sdkPath() + "/macos/arm64/bin/WorldEditor.app/Contents/MacOS/plugins"
        };
    } else {
        m_libPath = { mgr->sdkPath() + "/" + mgr->currentPlatformName() + "/arm64/static" };
    }

    NativeCodeBuilder::generateProject();

    TString buildFiles;
    TString fileReferences;
    TString groupFiles;
    TString sourceFiles;
    for(const TString &source : m_sources) {
        // Generate SHA1 hash for file ID
        std::string sourceStr = source.toStdString();
        std::string fileInput = sourceStr + "-file";
        std::string buildInput = sourceStr + "-build";
        
        // Hash file input
        unsigned char fileHash[SHA_DIGEST_LENGTH];
        EVP_MD_CTX *fileCtx = EVP_MD_CTX_new();
        EVP_DigestInit_ex(fileCtx, EVP_sha1(), nullptr);
        EVP_DigestUpdate(fileCtx, fileInput.c_str(), fileInput.size());
        unsigned int fileHashLen;
        EVP_DigestFinal_ex(fileCtx, fileHash, &fileHashLen);
        EVP_MD_CTX_free(fileCtx);
        
        // Hash build input
        unsigned char buildHash[SHA_DIGEST_LENGTH];
        EVP_MD_CTX *buildCtx = EVP_MD_CTX_new();
        EVP_DigestInit_ex(buildCtx, EVP_sha1(), nullptr);
        EVP_DigestUpdate(buildCtx, buildInput.c_str(), buildInput.size());
        unsigned int buildHashLen;
        EVP_DigestFinal_ex(buildCtx, buildHash, &buildHashLen);
        EVP_MD_CTX_free(buildCtx);
        
        // Convert to hex string
        auto toHex = [](const unsigned char* hash, int len) -> TString {
            TString result;
            const char* hexChars = "0123456789ABCDEF";
            for(int i = 0; i < len; ++i) {
                result += hexChars[(hash[i] >> 4) & 0xF];
                result += hexChars[hash[i] & 0xF];
            }
            return result;
        };
        
        TString fileId = toHex(fileHash, SHA_DIGEST_LENGTH).left(24);
        TString buildId = toHex(buildHash, SHA_DIGEST_LENGTH).left(24);
        TString fileType = Url(source).completeSuffix().toLower() == "h" ? "sourcecode.c.h" : "sourcecode.cpp.cpp";

        fileReferences += TString("\t\t%1 /* %2 */ = {isa = PBXFileReference; fileEncoding = 4; lastKnownFileType = %3; path = %2; sourceTree = SOURCE_ROOT; };\n").arg(fileId).arg(source).arg(fileType);
        groupFiles += TString("\t\t\t\t%1 /* %2 */,\n").arg(fileId).arg(source);
        if(fileType != "sourcecode.c.h") {
            buildFiles += TString("\t\t%1 /* %2 in Sources */ = {isa = PBXBuildFile; fileRef = %3 /* %2 */; };\n").arg(buildId).arg(source).arg(fileId);
            sourceFiles += TString("\t\t\t\t%1 /* %2 in Sources */,\n").arg(buildId).arg(source);
        }
    }
    m_values["${XcodeBuildFiles}"] = buildFiles;
    m_values["${XcodeFileReferences}"] = fileReferences;
    m_values["${XcodeGroupFiles}"] = groupFiles;
    m_values["${XcodeSourceFiles}"] = sourceFiles;

    if(mgr->currentPlatformName() == "tvos") {
        m_values[gSdkName] = "appletvos";
        m_values[gPlatformName] = "tvos";
        m_values[gDeviceFamily] = "3";
        m_values[gAppIcon] = "Brand Assets";
        m_values[gLaunchImage] = "";
    } else if(mgr->currentPlatformName() == "ios") {
        m_values[gSdkName] = "iphoneos";
        m_values[gPlatformName] = "ios";
        m_values[gDeviceFamily] = "1,2";
        m_values[gAppIcon] = "AppIcon";
        m_values[gLaunchImage] = "";
    } else {
        m_values[gSdkName] = "macosx";
        m_values[gDeviceFamily] = "";
        m_values[gPlatformName] = "macos";
        m_values[gAppIcon] = "AppIcon";
        m_values[gLaunchImage] = "";
    }

    m_project = mgr->cachePath() + "/" + mgr->currentPlatformName() + "/";

    if(mgr->currentPlatformName() == "macos") {
        updateTemplate(":/templates/xcode/desktop.pbxproj", m_project + mgr->projectName() + ".xcodeproj/project.pbxproj");
        updateTemplate(":/templates/xcode/macos.plist", m_project + "Info.plist");
    } else {
        updateTemplate(":/templates/xcode/mobile.pbxproj", m_project + mgr->projectName() + ".xcodeproj/project.pbxproj");
        updateTemplate(":/templates/xcode/LaunchScreen.storyboard", m_project + "LaunchScreen.storyboard");
        updateTemplate(":/templates/xcode/ios.plist", m_project + "Info.plist");
    }

    StringList res;

    if(mgr->currentPlatformName() == "tvos") {
        res = {
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon - App Store.imagestack/Back.imagestacklayer/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon - App Store.imagestack/Back.imagestacklayer/Content.imageset/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon - App Store.imagestack/Front.imagestacklayer/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon - App Store.imagestack/Front.imagestacklayer/Content.imageset/Contents.json",

            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Contents.json",

            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Back.imagestacklayer/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Back.imagestacklayer/Content.imageset/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Back.imagestacklayer/Content.imageset/1.png",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Back.imagestacklayer/Content.imageset/2.png",

            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Front.imagestacklayer/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Front.imagestacklayer/Content.imageset/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Front.imagestacklayer/Content.imageset/1.png",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/App Icon.imagestack/Front.imagestacklayer/Content.imageset/2.png",

            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image Wide.imageset/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image Wide.imageset/1.png",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image Wide.imageset/2.png",

            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image.imageset/Contents.json",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image.imageset/1.png",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/Top Shelf Image.imageset/2.png",
            "/tvos/Assets.xcassets/Brand Assets.brandassets/Contents.json",

            "/tvos/Assets.xcassets/Contents.json",
        };
    } if(mgr->currentPlatformName() == "ios") {
        res = {
            "/ios/Assets.xcassets/Contents.json",
            "/ios/Assets.xcassets/AppIcon.appiconset/Contents.json",
            "/ios/Assets.xcassets/AppIcon.appiconset/Dark.png",
            "/ios/Assets.xcassets/AppIcon.appiconset/Default.png",
            "/ios/Assets.xcassets/AppIcon.appiconset/Tinted.png"
        };
    } if(mgr->currentPlatformName() == "macos") {
        res = {
            "/macos/Assets.xcassets/Contents.json",
            "/macos/Assets.xcassets/AppIcon.appiconset/Contents.json",
            "/macos/Assets.xcassets/AppIcon.appiconset/1024.png"
        };
    }

    for(auto &it : res) {
        copyTempalte(TString(":/templates/xcode") + it, mgr->platformsPath() + it);
    }
}
