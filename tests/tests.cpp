#include <catch2/catch_all.hpp>
#include "resource_core.hpp"
#include <fstream>

using namespace lab4::resource;

// вспомогательная функция для создания временного файла
void create_test_file(const std::string& name, const std::string& content = "test data")
{
    std::ofstream out(name);
    out << content;
}

TEST_CASE("FileHandle RAII", "[filehandle]")
{
    // тестовый файл
    std::string filename = "test_raii.txt";
    create_test_file(filename);

    SECTION("Открытие и автоматическое закрытие")
    {
        {
            FileHandle fh(filename);
            REQUIRE(fh.is_open());
        } // здесь деструктор должен закрыть файл
    }

    SECTION("Ошибка при открытии несуществующего файла")
    {
        REQUIRE_THROWS_AS(FileHandle("nonexistent_file.txt"), ResourceError);
    }

    SECTION("Перемещение владения")
    {
        FileHandle fh1(filename);
        REQUIRE(fh1.is_open());

        FileHandle fh2(std::move(fh1));
        REQUIRE(fh2.is_open());
        REQUIRE_FALSE(fh1.is_open()); // старый объект больше не должен владеть файлом
    }

    SECTION("Перемещение владения (оператор =)")
    {
        std::string filename2 = "test_assign2.txt";
        create_test_file(filename2);

        FileHandle fh1(filename);
        FileHandle fh2(filename2);

        // присваиваем fh2 = std::move(fh1)
        fh2 = std::move(fh1);

        REQUIRE(fh2.is_open());
        REQUIRE_FALSE(fh1.is_open()); // fh1 больше не должен владеть файлом
    }

    SECTION("Чтение данных через get()")
    {
        std::string test_content = "test";
        std::string read_filename = "test_read.txt";
        create_test_file(read_filename, test_content);

        FileHandle fh(read_filename);
        REQUIRE(fh.is_open());

        std::string line;
        std::getline(fh.get(), line); // читаем строку через get()
        REQUIRE(line == test_content);
    }
}


TEST_CASE("ResourceManager cache", "[manager]")
{
    std::string filename = "test_manager.txt";
    create_test_file(filename);

    ResourceManager manager;

    SECTION("Повторный запрос возвращает тот же ресурс")
    {
        auto res1 = manager.get_resource(filename);
        auto res2 = manager.get_resource(filename);

        // должны быть одинаковыми, потому что это один и тот же shared_ptr
        REQUIRE(res1.get() == res2.get());
    }

    SECTION("Удаление ресурса из кеша")
    {
        auto res1 = manager.get_resource(filename);
        manager.remove_resource(filename);

        // запрашиваем снова — должен создаться новый объект
        auto res2 = manager.get_resource(filename);
        REQUIRE(res1.get() != res2.get());
    }

    SECTION("Ресурс удаляется, когда на него нет ссылок")
    {
        {
            auto res = manager.get_resource(filename);
            REQUIRE(res.use_count() == 1); // только наш shared_ptr
        } // res уничтожается, ресурс удаляется из памяти

        // теперь кеш должен создать новый ресурс
        auto res_new = manager.get_resource(filename);
        REQUIRE(res_new.use_count() == 1);
    }
}
// trigger