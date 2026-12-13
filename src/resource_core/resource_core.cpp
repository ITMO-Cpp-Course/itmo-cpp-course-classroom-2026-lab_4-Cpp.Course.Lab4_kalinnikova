#include "resource_core.hpp"
#include <memory> // для shared_ptr, weak_ptr, make_shared
#include <string>   // для std::string
#include <fstream> // std::ifstream
#include <utility> // std::move

namespace lab4::resource
{
// конструктор исключения
ResourceError::ResourceError(const std::string& message)
    : std::runtime_error(message) // передаём сообщение родительскому классу
{
    // в родительском классе уже все реализовано
}

// конструктор, открывающий файл
FileHandle::FileHandle(const std::string& filename)
{
    file_.open(filename); // открываем файл
    if (!file_.is_open()) // если файл не открылся
    {
        throw ResourceError("Не удалось открыть файл: " + filename);
    }
}

// деструктор
FileHandle::~FileHandle()
{
    // ifstream сам закроет файл в своём деструкторе
}

// конструктор перемещения
FileHandle::FileHandle(FileHandle&& other) noexcept : file_(std::move(other.file_))
{

}

// оператор присваивания перемещением
FileHandle& FileHandle::operator=(FileHandle&& other) noexcept
{
    if (this != &other) // проверка на самоприсваивание
    {
        if (file_.is_open())
        {
            file_.close();
        }
        // перемещаем поток из other в себя
        file_ = std::move(other.file_);
    }
    return *this; // возвращаем ссылку на себя
}

// закрытие файла
void FileHandle::close()
{
    if (file_.is_open())
    {
        file_.close();
    }
}

// геттер 
std::ifstream& FileHandle::get()
{
    return file_;
}

// проверка, открыт ли файл
bool FileHandle::is_open() const
{
    return file_.is_open();
}

// 
std::shared_ptr<FileHandle> ResourceManager::get_resource(const std::string& name)
{

    auto it = cache_.find(name); // find - метод словаря, который ищет ключ в словаре
                                 // если не найдет, возвращает cache_.end()
                                 // auto - автоматическое определение типа переменной (тут удобно, чтобы не писать
                                 // полное название типа) it - указатель на элемент словаря

    if (it != cache_.end())
    {
        // если нашли, пытаемся сделать shared_ptr из weak_ptr
        std::weak_ptr<FileHandle> weak = it->second; // it->second - слабая ссылка (жив/нет) на значение того, на что
                                                     // указывает it (первое - ключ, второе - значение)
        std::shared_ptr<FileHandle> existing = weak.lock(); // если объект жив, то lock вернет shared_ptr, а если нет,
                                                            // то вернет пустой shared_ptr (логически = false)

        if (existing) // если объект жив (нормальный shared_ptr)
        {
            return existing;
        }
        // если объект уже удалён, удаляем запись из кеша
        cache_.erase(it);
    }

    // если ресурса нет, создаём новый
    auto new_resource = std::make_shared<FileHandle>(
        name); // make_shared - создали и сразу завернули в shared_ptr (выделили память для объекта и счетчика)

    cache_[name] = std::weak_ptr<FileHandle>(new_resource); // сохраняем в кеш слабую ссылку на новый объект
    return new_resource;
}

// удаление из кэша
void ResourceManager::remove_resource(const std::string& name)
{
    cache_.erase(name);
}

} // namespace lab4::resource