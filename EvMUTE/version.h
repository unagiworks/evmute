#pragma once
/*
このファイルは、ビルド時のbefore_build.ps1により自動更新されます。
ビルド毎にassume-unchangedされるので、編集時は以下の操作を行う事。
git update-index --no-assume-unchanged version.h
*/
#define PROGRAM_NAME        /*$PROGRAMNAME$*/       "EvMUTE"
#define PROGRAM_FILENAME    /*$FILENAME$*/          "EvMUTE.exe"
#define COPYRIGHT                                   "Copyright 2019 UnagiWORKS"

#define VERSION             /*$BUILD_VERSION({0},{1},{2},{3})[{0}]$*/     1,0,4,0
#define VERSION_STR         /*$BUILD_VERSION$*/             "1.0.4.0"
#define BUILD_TAG           /*$BUILD_TAG_DESCRIBE$*/        "v1.0.4"
#define BUILD_TAG_MESSAGE   /*$BUILD_TAG_MESSAGE$*/         "Microsoft Store Only Release Version"
#define BUILD_TAKEOUT       /*$BUILD_TAKEAWAY$*/            ""
#define BUILD_RELEASE       /*$BUILD_RELEASE$*/             "-release"
#define BUILD_RELEASE_DIST  /*$BUILD_VERSION({3})[{0}]$*/   0
#define BUILD_TAG_DIRTYFLG  /*$BUILD_TAG_DIRTYFLG[{0}]$*/   0

#ifdef _DEBUG
    #define BUILD_CONFIG    "Debug"
#else
    #define BUILD_CONFIG    "Release"
#endif

#ifdef _WIN64
    #ifdef _M_ARM64
        #define BUILD_PLATFORM  "ARM64"
    #else
        #define BUILD_PLATFORM  "x64"
    #endif
#else
    #define BUILD_PLATFORM  "x86"
#endif

#ifdef _UWP
#define BUILD_VERSION       BUILD_TAG BUILD_TAKEOUT BUILD_RELEASE "/" BUILD_PLATFORM "(" BUILD_CONFIG "-UWP)"
#else
#define BUILD_VERSION       BUILD_TAG BUILD_TAKEOUT BUILD_RELEASE "/" BUILD_PLATFORM "(" BUILD_CONFIG ")"
#endif
#define BUILD_REPO          /*$SOURCE_REPOS$*/          "https://github.com/unagiworks/evmute.git"
#define BUILD_DATE          /*$BUILD_DATE(o)$*/        "2021-01-15T00:58:32.9522997+09:00"
