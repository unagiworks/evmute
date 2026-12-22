<#https://gist.github.com/unagix/6c38b5be06ffbe27b3b758db333c275f
 #License:NYSL(http://www.kmonos.net/nysl/)
* git tag
    v1.40.0
    Version1.40.0

* Artifact
BUILD_TAG
//v1.40.0-6-geb1d4cd-dirty-takeout-develop/x86(Debug) 
//1.40.0    version.
//6         build-number.
//geb1d4cd  commit-hash.
//dirty     working tree has local modification.
//takeaway  not on repository.
//develop   develop version. (build-number>0)
//release   release version. (build-number=0)

<major version>.<minor version>.<build number>.<revision> 

* Visual Studio Build Before Event
powershell -ExecutionPolicy RemoteSigned -File "$(ProjectDir)before_build.ps1" -Encoding UTF8 -AssumeUnchanged -TemplateFile "$(ProjectDir)version_template.h" -TargetFile "$(ProjectDir)version.h"

-TemplateFile [filename]
-TargetFile [filename]
-AssumeUnchanged
    git update-index --assume-unchanged <TargetFile>
-Encoding [encode]
    Ascii, BigEndianUnicode, BigEndianUTF32, Unicode, UTF32, UTF8
-DefaultFormat [format]
-NoTakeaway
-DirectReplace
-NoLightWeightTag

template example "Version_template.h"
------------
#define VERSION             /*$BUILD_VERSION({0},{1},{2},{3})[{0}]$*/     1,40,0,6
#define VERSION_STR         /*$BUILD_VERSION$*/         "1.40.0.6"
#define BUILD_TAG           /*$BUILD_TAG$*/             "v1.40.0"
#define BUILD_TAG_DESC      /*$BUILD_TAG_DESCRIBE$*/    "v1.40.0-6-geb1d4cb-dirty"
#define BUILD_TAG_MESSAGE   /*$BUILD_TAG_MESSAGE$*/     "Alpha Release 20190204"
#define BUILD_TAG_DIRTYFLG  /*$BUILD_TAG_DIRTYFLG$*/	1

#define BUILD_TAKEAWAY      /*$BUILD_TAKEAWAY$*/        ""
#define BUILD_RELEASE       /*$BUILD_RELEASE$*/         "-develop"
#define BUILD_DATE          /*$BUILD_DATE$*/            "2019-01-26T01:06:35.9120690+09:00"
#define BUILD_DATE_UTC      /*$BUILD_DATE_UTC$*/        "Fri, 25 Jan 2019 16:06:35 GMT"
#define BUILD_DATE_F        /*$BUILD_DATE(G)$*/         "2019/01/26 01:06:35"
#define BUILD_DATE_UTC_F    /*$BUILD_DATE_UTC(G)$*/     "2019/01/25 16:06:35"
#define BUILD_REPO          /*$BUILD_REPOS$*/           "https://github.com/unagix/"

// /*$TAG(OPTION)[FORMAT]$*/ replacearea
static const char* const VersionArray[] = { /*$BUILD_VERSION("{0}","{1:D2}","{2:D2}","{3:D2}")[{{ {0} }};]$*/ "1","40","00","06" };
------------
/*$BUILD_DEFAULTFORMAT["{0}";]$*/
constexpr auto VERSION_STR = /*$BUILD_VERSION$*/ "1.40.0.6";
constexpr auto BUILD_TAG   = /*$BUILD_TAG$*/     "v1.40.0-6-geb1d4cb-dirty";
------------
/*$BUILD_DIRECTREPLACE(TRUE)$*/
VALUE "FileVersion", /*$BUILD_VERSION({0},{1},{2},{3})[{0}]$*/
VALUE "ProductVersion", /*$BUILD_VERSION$*/
  to
VALUE "FileVersion", 0,1,0,1
VALUE "ProductVersion", "0.1.0.1"
------------
#>

Param(
      [Parameter(Mandatory = $true)]
        [string]$TemplateFile
    , [Parameter(Mandatory = $true)]
        [string]$TargetFile
    , [Parameter()]
        [string]$Encoding = 'UTF8'
    , [Parameter()]
        [string]$DefaultFormat
    , [Parameter()]
        [switch]$NoTakeaway = $false
    , [Parameter()]
        [switch]$AssumeUnchanged = $false
    , [Parameter()]
        [switch]$DirectReplace = $false
    , [Parameter()]
        [switch]$NoLightWeightTag = $false
)

$ErrorActionPreference = "Stop"

trap {
    $ErrorActionPreference = "Continue"
    Write-Error $Error[0]
    exit 1
    break
}

if($DirectReplace) {
    if($TemplateFile -eq $TargetFile) {
        Write-Error "In DirectReplace mode, Can not overwrite files."
    }
    if(! $DefaultFormat) {
        $DefaultFormat = '{0}'
    }
 } else {
    if(! $DefaultFormat) {
        $DefaultFormat = '"{0}"'
    }
}


# $TagRegexTag = '(?<tag>{0}\$(?<tagname>.+?)(\((?<option>.+)\))?(\[(?<format>.+)\])?\${1}\s*)(.*)$' -f '\<!--', '--\>'
$TagRegexTag    = '(?<tag>{0}\$(?<tagname>.+?)(\((?<option>.+)\))?(\[(?<format>.+)\])?\${1}\s*)(.*)$' -f '/\*', '\*/'
$TagRegexDirect = '(?<tag>)({0}\$(?<tagname>.+?)(\((?<option>.+)\))?(\[(?<format>.+)\])?\${1})' -f '', ''


function Update-ReplaceTag($tagregex, $line, $format, $value) {
    $line -creplace $tagregex, ('${tag}' + ($format -f $value))
}

function Update-BuildTags {
    process {
        $line = $_
        if($DirectReplace) {
            $tagregex = $TagRegexDirect
        }
        else {
            $tagregex = $TagRegexTag
        }
        if ($line -Match $tagregex) {
            $tagname = $Matches.tagname
            $option = $Matches.option
            $format = if ($Matches.format) { $Matches.format } else { $DefaultFormat }
            switch ($tagname) {
                'BUILD_DEFAULTFORMAT' {
                    $Script:DefaultFormat = $format
                }
                'BUILD_DIRECTREPLACE' {
                    if($option -eq 'true') {
                        $Script:DirectReplace = $true
                    } else {
                        $Script:DirectReplace = $false
                    }
                }
                'BUILD_DATE' {
                    $line = Update-ReplaceTag $tagregex $line $format (Get-Date).ToString( $(if ($option) { $option } else { 'r' }) )
                }
                'BUILD_DATE_UTC' {
                    $line = Update-ReplaceTag $tagregex $line $format (Get-Date).ToUniversalTime().ToString( $(if ($option) { $option } else { 'r' }) )
                }
                'BUILD_TAKEAWAY' {
                    $line = Update-ReplaceTag $tagregex $line $format $(if ($takeout) { '-takeaway' } else { '' } )
                }
                'BUILD_TAG_DIRTYFLG' {
                    $line = Update-ReplaceTag $tagregex $line $format $(if($takeout -or $gittagdesc -match '-dirty') { '1' } else { '0' } )
                }
                Default {
                    if (! $takeout) {
                        switch ($tagname) {
                            'BUILD_REPOS' {
                                $line = Update-ReplaceTag $tagregex $line $format $giturl
                            }
                            'BUILD_TAG' {
                                $line = Update-ReplaceTag $tagregex $line $format $gittag
                            }
                            'BUILD_TAG_DESCRIBE' {
                                $line = Update-ReplaceTag $tagregex $line $format $gittagdesc
                            }
                            'BUILD_TAG_MESSAGE' {
                                $line = Update-ReplaceTag $tagregex $line $format $gittagmessage
                            }
                            'BUILD_RELEASE' {
                                $line = Update-ReplaceTag $tagregex $line $format $(if ($devrev -eq 0) { '-release' } else { '-develop' } )
                            }
                            'BUILD_VERSION' {
                                $line = Update-ReplaceTag $tagregex $line $format ($(if ($option) { $option } else { '{0}.{1}.{2}.{3}' }) -f $v_major, $v_minor, $v_build, $v_revision)
                            }
                        }
                    }
                }
            }
        }
        $line
    }
}

$devrev = -1
$takeout = $True
$gittagmessage = ""

try {
    &"git" status | Out-Null
    if($?) {
        $giturl = &"git" remote get-url origin
        $takeout = $False
        if($NoLightWeightTag) {
            $gittag = &"git" describe --abbrev=0
            $gittagdesc = &"git" describe --dirty --always
            if(! $?) {
                $gittagdesc = "NoCommit"
            }
        } else {
            $gittag = &"git" describe --abbrev=0 --tag
            $gittagdesc = &"git" describe --dirty --always --tag
            if(! $?) {
                $gittagdesc = "NoCommit"
            }
        }
        if($gittag) {
            $gittagmessage = &"git" tag --format="%(subject)" -l "$gittag"
        }
    }
    if ($gittagdesc -match ".*([0-9]+?)\.([0-9]+?)\.([0-9]+?)-([0-9]+?)-(.*)") {
        $v_major	= [int]$Matches[1]
        $v_minor	= [int]$Matches[2]
        $v_build	= [int]$Matches[3]
        $v_revision	= [int]$Matches[4]
        $devrev = $v_revision
    }
    elseif ($gittagdesc -match ".*([0-9]+?)\.([0-9]+?)\.([0-9]+?)-dirty") {
        $v_major	= [int]$Matches[1]
        $v_minor	= [int]$Matches[2]
        $v_build	= [int]$Matches[3]
        $v_revision	= 0
        $devrev = -1
    }
    elseif ($gittagdesc -match ".*([0-9]+?)\.([0-9]+?)\.([0-9]+?)") {
        $v_major	= [int]$Matches[1]
        $v_minor	= [int]$Matches[2]
        $v_build	= [int]$Matches[3]
        $v_revision	= 0
        $devrev = 0
    }
    else {
        #none-version
        $v_major	= 0
        $v_minor	= 0
        $v_build	= 0
        $v_revision	= 0
        $devrev = -1
        $gittagdesc = "Incomplete-" + $gittagdesc
    }
}
catch {
    #non-git
}

if ($NoTakeaway -and $takeout) {
    Write-Error "No Takeaway"
}

Write-Output "#git describe:$gittagdesc"
Write-Output "#major:$v_major"
Write-Output "#minor:$v_minor"
Write-Output "#build:$v_build"
Write-Output "#revision:$v_revision"

$content = Get-Content -Encoding $Encoding $TemplateFile | Update-BuildTags

if ($AssumeUnchanged -and !$takeout) {
    &"git" update-index --assume-unchanged "$TargetFile"
}

$content | Set-Content -Encoding $Encoding $TargetFile

exit 0
