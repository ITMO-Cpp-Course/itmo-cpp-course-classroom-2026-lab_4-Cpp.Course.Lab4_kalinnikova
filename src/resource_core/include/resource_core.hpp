#pragma once

#include <fstream> // для работы с файлами (std::ifstream)
#include <memory>  // умные указатели
#include <stdexcept>
#include <string>
#include <unordered_map> // кеш

namespace lab4::resource
{
// класс нашей ошибки
class ResourceError : public std::runtime_error // наследование от std::runtime_error, чтобы использовать стандартный
                                                // механизм исключений
{
  public:
    // конструктор принимает сообщение об ошибке и передаёт его родителю
    explicit ResourceError(
        const std::string& message); // explicit - запретили компилятору автоматически превращать строку в нашу ошибку
};

// класс для владения файлом
class FileHandle
{
  private:
    std::ifstream file_;

  public:
    // конструктор, открывающий файл
    explicit FileHandle(const std::string& filename);

    // деструктор
    ~FileHandle();

    // запрещаем копирование
    FileHandle(const FileHandle&) = delete;            // при создании объекта
    FileHandle& operator=(const FileHandle&) = delete; // при перезаписи существующего

    // разрешаем перемещение
    FileHandle(FileHandle&& other) noexcept;            // при создании объекта
    FileHandle& operator=(FileHandle&& other) noexcept; // при перезаписи существующего

    // геттер для получения ссылки на ifstream
    std::ifstream& get();
    // проверка, открыт ли файл
    bool is_open() const;
    // закрытие файла (ручное)
    void close();
};

class ResourceManager
{
  private:
    // unordered_map - словарь: ключ - строка, значение - "существование" файла
    // std::weak_ptr - умный указатель, следящий за объектом под управлением shared_ptr, но не хранящий ничего, кроме
    // информации о том, жив ли объект (не помешает файлам закрыться, просто отметит, что больше их нет)
    std::unordered_map<std::string, std::weak_ptr<FileHandle>> cache_;

  public:
    // метод, дающий ресурс
    std::shared_ptr<FileHandle> get_resource(
        const std::string& name); // std::shared_ptr<> - умный указатель для разделяемого владения, он позволяет
                                  // нескольким частям программы делить владение одним файлом

    // удаление файла из кеша
    void remove_resource(const std::string& name);
};

} // namespace lab4::resource