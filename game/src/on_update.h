#ifndef OLDNAME_ON_UPDATE_H
#define OLDNAME_ON_UPDATE_H

// Windows 版从 GitHub Releases 检查更新与下载安装包。
// 只依赖 wininet.dll（动态加载）与 kernel32，不引入新的静态导入，保持 XP 兼容的 PE 依赖表。
// 网络操作都在后台线程执行，界面线程通过轮询读取结果。

#include <string>

namespace upd {

struct Result {
    std::string tag;        // 最新版本标签，如 v0.2.40
    std::string html_url;   // 发布页地址
    std::string asset_name; // 选中的安装包文件名
    std::string asset_url;  // 安装包下载地址
    std::string asset_sha256; // 完整安装包 SHA256（十六进制小写），来自 latest.json
    // Windows 差量更新包（latest.json 的 windows_delta / windows_delta_sha256，可选）
    std::string delta_url;
    std::string delta_sha256;
    long long delta_size = 0; // 差量包字节数（latest.json 的 windows_delta_size，可选）
    std::string note;       // 失败原因
    Result() {}
};

void init();
void shutdown();

// 开始检查最新 Release。已有任务在跑时返回 false。
// current_version 用来过滤 CDN 缓存返回的旧版本信息；为空则不过滤。
bool check_async(const std::string& current_version = std::string());
// 1 进行中，2 成功，3 失败。
int check_poll(Result& out);

// 开始下载。1 进行中，2 完成，3 失败。
// expected_sha256 非空时下载完成后校验文件哈希，不一致按失败处理并删除文件。
bool download_async(const std::string& url, const std::string& save_path, long long expect_size,
                    const std::string& expected_sha256);
int download_poll(long long& got, long long& total, std::string& err);
// 主动放弃当前下载任务（线程自然结束后丢弃结果）。
void download_cancel();

// 比较版本号：a 比 b 新返回 1，相同 0，更旧 -1。忽略前导 v。
int compare_version(const std::string& a, const std::string& b);

// 解析 GitHub releases 接口返回的 JSON，抽出标签、发布页与 Windows 安装包地址。
bool parse_latest_release(const std::string& json, Result& out);
// 解析 releases.atom 订阅。
bool parse_release_atom(const std::string& xml, Result& out);
// 解析仓库根目录的 latest.json（CDN 镜像与校验值来源，字段 tag、windows_setup、android_apk 及各自 sha256）。
bool parse_latest_json(const std::string& json, Result& out);
// 计算文件 SHA256，返回十六进制小写；文件不存在返回空串。
std::string file_sha256(const std::string& path);

// 更新包下载目录（Windows 为临时目录，Android 为应用私有 update 目录）。
std::string download_dir();
// 启动下载好的安装包：0 已发起，1 需要先授予安装权限（Android 已打开设置页），-1 失败。
int run_installer(const std::string& path);
// 用系统默认方式打开发布页。
bool open_url(const std::string& url);
// 在文件管理器中定位下载好的安装包（仅 Windows 有效）。
void reveal_file(const std::string& path);

// 应用 Windows 差量更新包（stored zip：target.txt、manifest.txt、files/<相对路径>）。
// 只覆盖与新版本清单不一致的文件，不运行安装程序。
// 返回 0 应用完成但需要重启，-1 失败（err 为原因），-2 当前版本过旧、需要改用完整安装包。
int delta_apply(const std::string& zip_path, const std::string& dest_dir, const std::string& expect_version,
                std::string& err);

}  // namespace upd

#endif
