#ifndef OLDNAME_ON_UPDATE_H
#define OLDNAME_ON_UPDATE_H

// Windows 版从 GitHub Releases 检查更新与下载安装包。
// 只依赖 wininet.dll（动态加载）与 kernel32，不引入新的静态导入，保持 XP 兼容的 PE 依赖表。
// 网络操作都在后台线程执行，界面线程通过轮询读取结果。

#include <string>

namespace upd {

struct Result {
    std::string tag;        // 最新版本标签，如 v0.2.31
    std::string html_url;   // 发布页地址
    std::string asset_name; // 选中的安装包文件名
    std::string asset_url;  // 安装包下载地址
    std::string note;       // 失败原因
    Result() {}
};

void init();
void shutdown();

// 开始检查最新 Release。已有任务在跑时返回 false。
bool check_async();
// 1 进行中，2 成功，3 失败。
int check_poll(Result& out);

// 开始下载。1 进行中，2 完成，3 失败。
bool download_async(const std::string& url, const std::string& save_path, long long expect_size);
int download_poll(long long& got, long long& total, std::string& err);
// 主动放弃当前下载任务（线程自然结束后丢弃结果）。
void download_cancel();

// 比较版本号：a 比 b 新返回 1，相同 0，更旧 -1。忽略前导 v。
int compare_version(const std::string& a, const std::string& b);

// 解析 GitHub releases 接口返回的 JSON，抽出标签、发布页与 Windows 安装包地址。
bool parse_latest_release(const std::string& json, Result& out);
// 解析 releases.atom 订阅（不受 REST 限流影响，作为主来源）。
bool parse_release_atom(const std::string& xml, Result& out);

}  // namespace upd

#endif
