; 《旧名字》Windows 安装包脚本
; 构建：installer\nsis\nsis-3.10\makensis.exe /INPUTCHARSET UTF8
;     /DSRCDIR=installer\staging\runtime /DOUTDIR=dist /DICON=game\src\app.ico installer\OldName.nsi
;
; 设计口径：
; - 按当前用户安装，不需要管理员权限；默认目录 %LOCALAPPDATA%\OldName。
; - 存档与结局统计在 %APPDATA%\OldName\save，卸载时保留；回退到安装目录的 save 也保留。
; - 不写系统级注册表，只写 HKCU 下的卸载信息与安装目录。

Unicode true

!include "MUI2.nsh"
!include "WinMessages.nsh"
!include "LogicLib.nsh"

; 打包时传入绝对路径；单独编译时按 installer 目录取默认值。
!ifndef SRCDIR
  !define SRCDIR "staging\runtime"
!endif
!ifndef OUTDIR
  !define OUTDIR "..\dist"
!endif
!ifndef ICON
  !define ICON "..\game\src\app.ico"
!endif

!define APP_NAME "旧名字"
!define APP_VERSION "0.2.31"
!define APP_EXE "OldName.exe"
!define PUBLISHER "旧名字"
!define APP_CLASS "OldNameMainWindow"
!define APP_REG_KEY "Software\OldName"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\OldName"
!define DEFAULT_INSTDIR "$LOCALAPPDATA\OldName"
!define SAVE_NOTE "$APPDATA\OldName"

Name "${APP_NAME} ${APP_VERSION}"
Caption "${APP_NAME} ${APP_VERSION} 安装"
!ifdef NOMUSIC
OutFile "${OUTDIR}\OldName-${APP_VERSION}-nomusic-setup.exe"
!else
OutFile "${OUTDIR}\OldName-${APP_VERSION}-setup.exe"
!endif
InstallDir "${DEFAULT_INSTDIR}"
InstallDirRegKey HKCU "${APP_REG_KEY}" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 32
BrandingText "${APP_NAME} ${APP_VERSION}"

Icon "${ICON}"
UninstallIcon "${ICON}"

VIProductVersion "0.2.1.0"
VIAddVersionKey /LANG=2052 "ProductName" "${APP_NAME}"
VIAddVersionKey /LANG=2052 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=2052 "FileDescription" "${APP_NAME} ${APP_VERSION} 安装程序"
VIAddVersionKey /LANG=2052 "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=2052 "ProductVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=2052 "LegalCopyright" ""

;--------------------------------
; 界面文字
;--------------------------------

!define MUI_ABORTWARNING
!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"

!define MUI_WELCOMEPAGE_TITLE "安装 ${APP_NAME} ${APP_VERSION}"
!ifdef NOMUSIC
!define MUI_WELCOMEPAGE_TEXT "《旧名字》是一部第一人称视觉小说。这是无配乐版，不含 MP3 配乐，程序运行时自动静音，其余内容与普通版一致。安装程序会把程序、运行数据、剧本文本和说明写入当前用户的目录，不需要管理员权限。$\r$\n$\r$\n默认安装位置是 %LOCALAPPDATA%\OldName，也可以在这一步改成别的可写目录。$\r$\n$\r$\n存档与结局统计保存在 %APPDATA%\OldName，卸载时不会删除。$\r$\n$\r$\n单击“下一步”继续。"
!else
!define MUI_WELCOMEPAGE_TEXT "《旧名字》是一部第一人称视觉小说。安装程序会把程序、运行数据、剧本文本和说明写入当前用户的目录，不需要管理员权限。$\r$\n$\r$\n默认安装位置是 %LOCALAPPDATA%\OldName，也可以在这一步改成别的可写目录。$\r$\n$\r$\n存档与结局统计保存在 %APPDATA%\OldName，卸载时不会删除。$\r$\n$\r$\n单击“下一步”继续。"
!endif

!define MUI_DIRECTORYPAGE_TEXT_TOP "选择安装位置。当前用户可写的目录即可，不需要管理员权限。安装不会覆盖或删除已有的存档。"

!define MUI_FINISHPAGE_TITLE "安装完成"
!define MUI_FINISHPAGE_TEXT "《旧名字》已安装。$\r$\n$\r$\n程序、运行数据、剧本文本和说明都在安装目录中。存档与结局统计保存在 %APPDATA%\OldName，卸载时不会删除。$\r$\n$\r$\n单击“完成”关闭安装程序。"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "运行《旧名字》"
!define MUI_FINISHPAGE_NOREBOOTSUPPORT

!define MUI_UNCONFIRMPAGE_TEXT_TOP "卸载会移除《旧名字》的程序、运行数据、剧本文本、开始菜单与桌面快捷方式。$\r$\n$\r$\n存档与结局统计保存在 %APPDATA%\OldName，卸载不会删除；如果存档曾经回退到安装目录的 save 文件夹，也会保留。$\r$\n$\r$\n确定要卸载吗？"
!define MUI_UNCONFIRMPAGE_TEXT_LOCATION "卸载位置："

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!define MUI_FINISHPAGE_TEXT "《旧名字》已从本机卸载。$\r$\n$\r$\n存档与结局统计仍保留在 %APPDATA%\OldName，重新安装后可以继续读取。$\r$\n$\r$\n单击“完成”关闭卸载程序。"
!insertmacro MUI_UNPAGE_FINISH

!insertmacro MUI_LANGUAGE "SimpChinese"

;--------------------------------
; 关闭正在运行的游戏
;--------------------------------

Function CloseRunningApp
    FindWindow $0 "${APP_CLASS}" ""
    StrCmp $0 0 close_done
    SendMessage $0 ${WM_CLOSE} 0 0
    Sleep 1500
    FindWindow $0 "${APP_CLASS}" ""
    StrCmp $0 0 close_done
    nsExec::ExecToLog '"$SYSDIR\taskkill.exe" /F /IM ${APP_EXE}'
    Pop $0
    Sleep 800
close_done:
FunctionEnd

Function .onInit
    Call CloseRunningApp
FunctionEnd

;--------------------------------
; 安装
;--------------------------------

Section "主程序" SEC_APP
    SectionIn RO
    SetShellVarContext current
    CreateDirectory "$INSTDIR"

    ; 运行数据与剧本文本每次完整替换，避免旧版本残留；save 目录不在清理范围内。
    RMDir /r "$INSTDIR\data"
    RMDir /r "$INSTDIR\script"

    SetOutPath "$INSTDIR"
    SetOverwrite on
    File /r "${SRCDIR}\*.*"
    WriteUninstaller "$INSTDIR\Uninstall.exe"

    CreateDirectory "$SMPROGRAMS\旧名字"
    CreateShortCut "$SMPROGRAMS\旧名字\旧名字.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
    CreateShortCut "$SMPROGRAMS\旧名字\卸载旧名字.lnk" "$INSTDIR\Uninstall.exe" "" "$INSTDIR\Uninstall.exe" 0
    CreateShortCut "$DESKTOP\旧名字.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0

    WriteRegStr HKCU "${APP_REG_KEY}" "InstallDir" "$INSTDIR"
    WriteRegStr HKCU "${APP_REG_KEY}" "Version" "${APP_VERSION}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${APP_VERSION}"
    WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "${PUBLISHER}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
    WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
    WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" "$\"$INSTDIR\Uninstall.exe$\" /S"
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
SectionEnd

;--------------------------------
; 卸载
;--------------------------------

Function un.CloseRunningApp
    FindWindow $0 "${APP_CLASS}" ""
    StrCmp $0 0 close_done
    SendMessage $0 ${WM_CLOSE} 0 0
    Sleep 1500
    FindWindow $0 "${APP_CLASS}" ""
    StrCmp $0 0 close_done
    nsExec::ExecToLog '"$SYSDIR\taskkill.exe" /F /IM ${APP_EXE}'
    Pop $0
    Sleep 800
close_done:
FunctionEnd

Function un.onInit
    Call un.CloseRunningApp
FunctionEnd

Section "Uninstall"
    SetShellVarContext current

    ; $INSTDIR 由 WriteUninstaller 时的安装位置写入卸载程序，不能用注册表值覆盖它。
    ; 注册表不可写或已被清理时，卸载仍会作用在真实安装目录。
    Call un.CloseRunningApp

    Delete "$INSTDIR\${APP_EXE}"
    Delete "$INSTDIR\start.bat"
    Delete "$INSTDIR\说明.txt"
    Delete "$INSTDIR\THIRD_PARTY.md"
    Delete "$INSTDIR\README_游戏.md"
    Delete "$INSTDIR\LICENSE"
    Delete "$INSTDIR\CHANGELOG.md"
    RMDir /r "$INSTDIR\data"
    RMDir /r "$INSTDIR\script"
    Delete "$INSTDIR\Uninstall.exe"

    ; 有意不删除 $INSTDIR\save 与 $APPDATA\OldName，存档和结局统计留在原处。
    RMDir "$INSTDIR"

    Delete "$SMPROGRAMS\旧名字\旧名字.lnk"
    Delete "$SMPROGRAMS\旧名字\卸载旧名字.lnk"
    RMDir "$SMPROGRAMS\旧名字"
    Delete "$DESKTOP\旧名字.lnk"

    DeleteRegKey HKCU "${UNINST_KEY}"
    DeleteRegKey HKCU "${APP_REG_KEY}"
SectionEnd
