#include "BackupService.h"
#include "PasswordHasher.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

using namespace std;

namespace sms {
namespace {

namespace fs = filesystem;

const vector<string> DataFiles = {
    "users.txt", "students.txt", "classes.txt", "courses.txt", "scores.txt"
};

bool validName(const string& name) {
    const string alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_";
    return !name.empty() && name.size() <= 60
           && name.find_first_not_of(alphabet) == string::npos;
}

bool hasDataFile(const fs::path& path) {
    if (fs::is_symlink(path)) throw runtime_error("数据路径不能是符号链接。");
    if (!fs::exists(path)) return false;
    if (!fs::is_regular_file(path)) throw runtime_error("数据路径不是普通文件。");
    return true;
}

string readBytes(const fs::path& path) {
    ifstream file(path, ios::binary);
    if (!file) throw runtime_error("无法读取 " + path.filename().string());
    ostringstream content;
    // 分块读取，同时检查文件末尾和读取错误。
    char buffer[4096];
    while (file.read(buffer, sizeof(buffer))) {
        content.write(buffer, file.gcount());
    }
    if (file.bad() || !file.eof()) throw runtime_error("读取文件失败。");
    content.write(buffer, file.gcount());
    return content.str();
}

void writeBytes(const fs::path& path, const string& content) {
    ofstream file(path, ios::binary);
    if (!file) throw runtime_error("无法写入 " + path.filename().string());
    file << content;
    file.close();
    if (!file) throw runtime_error("写入文件失败。");
}

void removeStage(const fs::path& stage) {
    error_code ignored;
    fs::remove_all(stage, ignored);
}

struct RestoreFile {
    string name;
    bool hadOriginal;
    bool hasBackup;
};

bool rollBack(const fs::path& directory, const fs::path& stage,
              const vector<RestoreFile>& files, size_t applied) {
    bool ok = true;
    while (applied > 0) {
        const RestoreFile& file = files[--applied];
        error_code error;
        if (file.hadOriginal) fs::rename(stage / "old" / file.name, directory / file.name, error);
        else if (file.hasBackup) fs::remove(directory / file.name, error);
        if (error) ok = false;
    }
    return ok;
}

}  // namespace

bool createDataBackup(const string& dataDirectory, const string& name, string& error) {
    error.clear();
    if (!validName(name)) {
        error = "备份名称请使用字母、数字、下划线或连字符，最长 60 位。";
        return false;
    }

    const fs::path directory(dataDirectory);
    const auto backupRoot = directory / "backups";
    const auto backup = backupRoot / name;
    const auto stage = backupRoot / (name + ".tmp");
    bool createdStage = false;
    try {
        if (!fs::is_directory(directory)) throw runtime_error("找不到数据目录。");
        fs::create_directories(backupRoot);
        if (fs::exists(backup)) throw runtime_error("同名备份已存在。");
        if (!fs::create_directory(stage)) throw runtime_error("无法创建备份临时目录。");
        createdStage = true;

        ostringstream manifest;
        manifest << "SMS_BACKUP_1\n";
        for (const string& filename : DataFiles) {
            const auto source = directory / filename;
            if (hasDataFile(source)) {
                const string content = readBytes(source);
                writeBytes(stage / filename, content);
                manifest << filename << ' ' << sha256Hex(content) << '\n';
            } else {
                manifest << filename << " -\n";
            }
        }
        writeBytes(stage / "manifest.txt", manifest.str());
        fs::rename(stage, backup);
        return true;
    } catch (const exception& ex) {
        if (createdStage) removeStage(stage);
        error = ex.what();
        return false;
    }
}

bool restoreDataBackup(const string& dataDirectory, const string& name, string& error) {
    error.clear();
    if (!validName(name)) {
        error = "备份名称格式不正确。";
        return false;
    }

    const fs::path directory(dataDirectory);
    const auto backup = directory / "backups" / name;
    const auto stage = directory / ".restore-stage";
    bool createdStage = false;
    vector<RestoreFile> files;
    size_t applied = 0;
    try {
        if (!hasDataFile(backup / "manifest.txt")) throw runtime_error("找不到备份清单。");
        istringstream manifest(readBytes(backup / "manifest.txt"));
        string version;
        if (!(manifest >> version) || version != "SMS_BACKUP_1") {
            throw runtime_error("备份清单版本不正确。");
        }
        if (!fs::create_directory(stage)) throw runtime_error("已有恢复任务或临时目录。");
        createdStage = true;
        fs::create_directory(stage / "old");
        fs::create_directory(stage / "new");

        // 所有备份文件校验成功后，才会修改实际数据。
        for (const string& filename : DataFiles) {
            string listedName, digest;
            if (!(manifest >> listedName >> digest) || listedName != filename) {
                throw runtime_error("备份清单不完整。");
            }

            const auto source = backup / filename;
            const bool backedUp = hasDataFile(source);
            if (backedUp != (digest != "-")) throw runtime_error("备份文件不完整。");
            if (backedUp) {
                const string content = readBytes(source);
                if (sha256Hex(content) != digest) throw runtime_error(filename + " 校验失败。");
                writeBytes(stage / "new" / filename, content);
            }

            const auto current = directory / filename;
            const bool exists = hasDataFile(current);
            if (exists) writeBytes(stage / "old" / filename, readBytes(current));
            files.push_back({filename, exists, backedUp});
        }
        string extra;
        if (manifest >> extra) throw runtime_error("备份清单有额外记录。");

        for (const RestoreFile& file : files) {
            const auto current = directory / file.name;
            if (file.hasBackup) fs::rename(stage / "new" / file.name, current);
            else if (file.hadOriginal) fs::remove(current);
            ++applied;
        }
        removeStage(stage);
        return true;
    } catch (const exception& ex) {
        error = ex.what();
        if (createdStage && rollBack(directory, stage, files, applied)) {
            removeStage(stage);
        } else if (createdStage) {
            error += " 自动回滚遇到错误，原文件副本在 .restore-stage/old。";
        }
        return false;
    }
}

}  // namespace sms
