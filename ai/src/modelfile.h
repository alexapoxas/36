// Где лежит модель mentor.gguf: внутри приложения (assets/models), в папке приложения на устройстве или рядом
// с программой на компьютере.
#pragma once

#include <QString>
#include <cstdio>
#include <functional>

namespace modelfile {

struct Source {
    std::FILE* file = nullptr; // открыт на начале модели (модель прямо внутри APK, без копии)
    QString path;              // или обычный файл
    bool ok() const { return file || !path.isEmpty(); }
};

bool exists();
// Модель внутри APK читается без копии, если её начало выровнено (32 байта); иначе один раз копируется
// в папку приложения. copying(доля) вызывается только при копировании; вернула false — копирование прервано.
Source open(const std::function<bool(double)>& copying, QString* error);

} // namespace modelfile
