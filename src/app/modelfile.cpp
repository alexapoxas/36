#include "modelfile.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>
#include <vector>
#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <unistd.h>
#endif

namespace modelfile {

namespace {

const QString kName = QStringLiteral("mentor.gguf");
constexpr qint64 kAlign = 32;            // GGUF: выравнивание данных
constexpr size_t kChunk = 4 * 1024 * 1024;

QString privatePath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/models/") + kName;
}

QString plainFile() {
    QStringList dirs{qEnvironmentVariable("P36AI_MODEL_DIR")};
#ifdef Q_OS_ANDROID

    // /sdcard/Android/data/<пакет>/files/models — сюда модель можно положить с компьютера (adb push).
    const QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    const QJniObject dir = ctx.callObjectMethod("getExternalFilesDir", "(Ljava/lang/String;)Ljava/io/File;", nullptr);
    if (dir.isValid()) dirs << dir.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;").toString() + QStringLiteral("/models");
#else
    dirs << QCoreApplication::applicationDirPath() + QStringLiteral("/models") << QStringLiteral(P36AI_DEV_MODEL_DIR);
#endif
    for (const QString& d : dirs)
        if (!d.isEmpty() && QFileInfo::exists(d + QLatin1Char('/') + kName)) return d + QLatin1Char('/') + kName;
    return {};
}

#ifdef Q_OS_ANDROID
AAsset* openAsset() {
    QJniEnvironment env;
    const QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    static const QJniObject manager = ctx.callObjectMethod("getAssets", "()Landroid/content/res/AssetManager;");
    if (!manager.isValid()) return nullptr;
    AAssetManager* m = AAssetManager_fromJava(env.jniEnv(), manager.object());
    return m ? AAssetManager_open(m, "models/mentor.gguf", AASSET_MODE_STREAMING) : nullptr;
}
#endif

} // namespace

bool exists() {
    if (!plainFile().isEmpty()) return true;
#ifdef Q_OS_ANDROID
    if (AAsset* a = openAsset()) {
        AAsset_close(a);
        return true;
    }
#endif
    return false;
}

Source open(const std::function<bool(double)>& copying, QString* error) {
    if (const QString p = plainFile(); !p.isEmpty()) return {nullptr, p};
#ifdef Q_OS_ANDROID
    AAsset* asset = openAsset();
    if (!asset) {
        *error = QStringLiteral("missing");
        return {};
    }
    const qint64 size = AAsset_getLength64(asset);
    off64_t start = 0, length = 0;
    const int fd = AAsset_openFileDescriptor64(asset, &start, &length); // < 0, если ресурс сжат
    if (fd >= 0) {
        if (start % kAlign == 0)
            if (std::FILE* f = fdopen(fd, "rb")) {
                if (fseeko64(f, start, SEEK_SET) == 0) {
                    AAsset_close(asset);
                    return {f, {}};
                }
                std::fclose(f);
                AAsset_close(asset);
                *error = QStringLiteral("io");
                return {};
            }
        ::close(fd);
    }
    // Копия: имя с размером, чтобы после обновления модели старая копия не использовалась.
    const QString target = privatePath() + QLatin1Char('.') + QString::number(size);
    if (QFileInfo(target).size() == size) {
        AAsset_close(asset);
        return {nullptr, target};
    }
    QDir dir(QFileInfo(target).absolutePath());
    dir.mkpath(QStringLiteral("."));
    for (const QString& old : dir.entryList({kName + QStringLiteral(".*")}, QDir::Files)) dir.remove(old);
    if (QStorageInfo(dir).bytesAvailable() < size + size / 20) {
        AAsset_close(asset);
        *error = QStringLiteral("space");
        return {};
    }
    const QString part = target + QStringLiteral(".part");
    QFile out(part);
    bool ok = out.open(QIODevice::WriteOnly);
    std::vector<char> buf(kChunk);
    qint64 done = 0;
    while (ok && done < size) {
        const int n = AAsset_read(asset, buf.data(), buf.size());
        ok = n > 0 && out.write(buf.data(), n) == n;
        done += n;
        if (ok && !copying(static_cast<double>(done) / size)) ok = false;
    }
    AAsset_close(asset);
    out.close();
    if (!ok || out.error() != QFile::NoError || !QFile::rename(part, target)) {
        QFile::remove(part);
        *error = QStringLiteral("io");
        return {};
    }
    return {nullptr, target};
#else
    Q_UNUSED(copying)
    *error = QStringLiteral("missing");
    return {};
#endif
}

} // namespace modelfile
