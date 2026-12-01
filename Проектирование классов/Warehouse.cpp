#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <windows.h> 

//предмет
class Item {
private:
    std::string sku;       // артикул 
    std::string title;     // название
    std::string category;  // категория товара
    double width = 0.0;
    double height = 0.0;
    double length = 0.0;

public:
    // основной конструктор
    Item(std::string item_sku, std::string item_title, std::string item_cat,
         double w, double h, double l)
        : sku(std::move(item_sku)),
          title(std::move(item_title)),
          category(std::move(item_cat)),
          width(w), height(h), length(l) {}

    // конструктор для кубических товаров
    explicit Item(std::string item_sku, std::string item_title, std::string item_cat, double side)
        : Item(std::move(item_sku), std::move(item_title), std::move(item_cat), side, side, side) {}

    // Виртуальный деструктор для безопасного полиморфного удаления (delete item)
    virtual ~Item() = default;

    // возврат константной ссылки 
    const std::string& get_sku() const { return sku; }
    const std::string& get_title() const { return title; }
    const std::string& get_category() const { return category; }

    // Вычисление объема 
    double get_volume() const {
        return width * height * length;
    }

    // чисто виртуальный метод расчета стоимости хранения
    virtual double calculate_storage_cost() const = 0;

    // проверка условий хранения на стеллаже
    virtual bool can_store_on(double rack_temp, bool rack_has_cushion) const {
        return true;
    }

    // виртуальный метод для переопределения в наследниках
    virtual void print_info() const {
        std::cout << "[" << sku << "] " << title 
                  << " | Категория: " << category 
                  << " | Объем: " << get_volume() << " м3"
                  << " | Тариф: " << calculate_storage_cost() << " руб/сут\n";
    }
};

// класс обычного товара
class StandardItem : public Item {
public:
    StandardItem(std::string item_sku, std::string item_title, std::string item_cat,
                 double w, double h, double l)
        : Item(std::move(item_sku), std::move(item_title), std::move(item_cat), w, h, l) {}

    explicit StandardItem(std::string item_sku, std::string item_title, std::string item_cat, double side)
        : Item(std::move(item_sku), std::move(item_title), std::move(item_cat), side) {}

    double calculate_storage_cost() const override {
        return get_volume() * 120.0;
    }
};

// класс FragileItem (одиночное наследование от Item)
class FragileItem : public Item {
private:
    double max_impact_force = 0.0;     // Предельная нагрузка / сила удара (в Н)
    bool requires_cushioning = true;   // Требуется ли амортизация (пупырка/поролон)

public:
    // конструктор - инициализирует базовый класс Item, затем свои поля
    FragileItem(std::string item_sku, std::string item_title, std::string item_cat,
                double w, double h, double l, 
                double max_force, bool need_cushioning = true)
        : Item(std::move(item_sku), std::move(item_title), std::move(item_cat), w, h, l),
          max_impact_force(max_force),
          requires_cushioning(need_cushioning) {}

    // конструктор для кубического хрупкого товара
    explicit FragileItem(std::string item_sku, std::string item_title, std::string item_cat,
                         double side, double max_force)
        : FragileItem(std::move(item_sku), std::move(item_title), std::move(item_cat),
                      side, side, side, max_force, true) {}

    double get_max_impact_force() const { return max_impact_force; }
    bool get_requires_cushioning() const { return requires_cushioning; }

    // тариф и проверка наличия мягких полок на стеллаже
    double calculate_storage_cost() const override {
        return get_volume() * 250.0 + (requires_cushioning ? 50.0 : 0.0);
    }

    bool can_store_on(double rack_temp, bool rack_has_cushion) const override {
        if (requires_cushioning && !rack_has_cushion) return false;
        return true;
    }

    // переопределение виртуального метода базового класса
    void print_info() const override {
        Item::print_info();
        std::cout << "    └── [ХРУПКИЙ ГРУЗ] Нагрузка до: " 
                  << max_impact_force << " Н | Амортизация: " 
                  << (requires_cushioning ? "Да" : "Нет") << "\n";
    }
};

// класс скоропортящегося товара
class PerishableItem : public Item {
private:
    double required_temp = 4.0;
    int shelf_life_days = 7;

public:
    PerishableItem(std::string item_sku, std::string item_title, std::string item_cat,
                   double w, double h, double l, double temp, int days)
        : Item(std::move(item_sku), std::move(item_title), std::move(item_cat), w, h, l),
          required_temp(temp), shelf_life_days(days) {}

    double calculate_storage_cost() const override {
        return get_volume() * 320.0 + (required_temp < 0.0 ? 100.0 : 40.0);
    }

    bool can_store_on(double rack_temp, bool rack_has_cushion) const override {
        return rack_temp <= required_temp + 2.0;
    }

    void print_info() const override {
        Item::print_info();
        std::cout << "    └── [СКОРОПОРТЯЩИЙСЯ] Температура: " 
                  << required_temp << "°C | Срок годности: " 
                  << shelf_life_days << " дн.\n";
    }
};

// структура стеллажа (зона адресного хранения внутри склада)
struct Rack {
    std::string code;               // номер/код стеллажа (например, "A-1")
    double max_capacity = 0.0;      // вместимость конкретного стеллажа
    double temperature = 20.0;      // температурный режим зоны стеллажа
    bool has_cushioning = false;    // оборудован ли стеллаж амортизацией
    std::vector<Item*> items;       // товары, лежащие именно на этом стеллаже

    double get_used_volume() const {
        double total = 0.0;
        for (const Item* item : items) {
            total += item->get_volume();
        }
        return total;
    }
};

// 2. склад (контейнер-владелец)
class Warehouse {
private:
    std::string name;
    // список стеллажей склада (композиция)
    std::vector<Rack> racks;

public:
    // конструктор склада
    Warehouse(std::string wh_name)
        : name(std::move(wh_name)) {}

    // запрет копирования объекта склада
    Warehouse(const Warehouse&) = delete;
    Warehouse& operator=(const Warehouse&) = delete;

    // деструктор
    ~Warehouse() {
        // очищаем память товаров со всех стеллажей
        for (Rack& rack : racks) {
            for (Item* item : rack.items) {
                delete item;
            }
        }
    }

    // добавление нового стеллажа/зоны на склад
    void add_rack(std::string code, double capacity, double temp = 20.0, bool cushioning = false) {
        racks.push_back({std::move(code), capacity, temp, cushioning, {}});
    }

    // общая вместимость всех стеллажей склада
    double get_total_capacity() const {
        double total = 0.0;
        for (const Rack& rack : racks) {
            total += rack.max_capacity;
        }
        return total;
    }

    // занятый объем
    double get_current_volume() const {
        double total = 0.0;
        for (const Rack& rack : racks) {
            total += rack.get_used_volume();
        }
        return total;
    }

    // подсчет дневной выручки по всем стеллажам
    double calculate_daily_revenue() const {
        double revenue = 0.0;
        for (const Rack& rack : racks) {
            for (const Item* item : rack.items) {
                revenue += item->calculate_storage_cost();
            }
        }
        return revenue;
    }

    // прием товара на склад
    bool add_item(Item* item) {
        if (!item) return false;

        // ищем первый подходящий по условиям и месту стеллаж
        for (Rack& rack : racks) {
            bool has_space = (rack.get_used_volume() + item->get_volume() <= rack.max_capacity);
            bool conditions_ok = item->can_store_on(rack.temperature, rack.has_cushioning);

            if (has_space && conditions_ok) {
                rack.items.push_back(item);
                std::cout << "[Приемка] Товар '" << item->get_title() 
                          << "' размещен на складе '" << name << "', стеллаж [" << rack.code << "]\n";
                return true;
            }
        }

        std::cout << "Ошибка: На складе '" << name << "' нет подходящего стеллажа или места для '" 
                  << item->get_title() << "'\n";
        return false;
    }

    // поиск товара по артикулу (возвращает точный адрес)
    std::string find_item_location(const std::string& sku) const {
        for (const Rack& rack : racks) {
            for (const Item* item : rack.items) {
                if (item->get_sku() == sku) {
                    return "Склад '" + name + "', стеллаж [" + rack.code + "]";
                }
            }
        }
        return "Товар [" + sku + "] на складе '" + name + "' не найден";
    }

    // передача товара по артикулу
    Item* take_item(const std::string& sku) {
        // ищем товар по всем стеллажам и снимаем его с нужной полки
        for (Rack& rack : racks) {
            for (auto it = rack.items.begin(); it != rack.items.end(); ++it) {
                if ((*it)->get_sku() == sku) {
                    Item* target = *it;
                    rack.items.erase(it); // Убираем из вектора склада
                    return target;        // Отдаем наружу
                }
            }
        }
        return nullptr;
    }

    // подсчет товаров по категориям
    std::map<std::string, int> get_category_stats() const {
        std::map<std::string, int> stats;
        for (const Rack& rack : racks) {
            for (const Item* item : rack.items) {
                stats[item->get_category()]++;
            }
        }
        return stats;
    }

    void print_inventory() const {
        std::cout << "========================================\n";
        std::cout << "Склад: " << name << "\n";
        std::cout << "Загрузка: " << get_current_volume() << " / " << get_total_capacity() << " м3\n";
        std::cout << "Суточная выручка: " << calculate_daily_revenue() << " руб.\n";
        
        // вывод инвентаря с разбивкой по конкретным стеллажам
        std::cout << "\nЗоны и стеллажи:\n";
        for (const Rack& rack : racks) {
            std::cout << "  [Стеллаж " << rack.code << " | Темп: " << rack.temperature 
                      << "°C | Занято: " << rack.get_used_volume() << "/" << rack.max_capacity << " м3]\n";
            if (rack.items.empty()) {
                std::cout << "    (пусто)\n";
            } else {
                for (const Item* item : rack.items) {
                    std::cout << "    ";
                    item->print_info();
                }
            }
        }

        std::cout << "\nРаспределение по категориям:\n";
        auto stats = get_category_stats();
        for (const auto& [cat, count] : stats) {
            std::cout << "  - " << cat << ": " << count << " шт.\n";
        }
        std::cout << "========================================\n\n";
    }
};

bool transfer_item(Warehouse& from, Warehouse& to, const std::string& sku) {
    Item* item = from.take_item(sku);
    if (!item) {
        std::cout << "Перемещение не удалось: товар с артикулом " << sku << " не найден.\n";
        return false;
    }

    if (to.add_item(item)) {
        std::cout << "Успешно перемещен товар [" << sku << "] " << item->get_title() << "\n\n";
        return true;
    }

    // Если на целевом складе не хватило места, возвращаем назад
    from.add_item(item);
    std::cout << "Откат операции: товар возвращен на исходный склад.\n\n";
    return false;
}

// демонстрации работы базового и производного классов
int main() {
    SetConsoleOutputCP(CP_UTF8);

    Warehouse central_hub("Центральный склад");
    // настраиваем зонирование (стеллажи с разными условиями)
    central_hub.add_rack("STD-A1", 30.0, 20.0, false); // Обычный стеллаж
    central_hub.add_rack("COLD-B1", 10.0, 3.0, false); // Холодильная зона
    central_hub.add_rack("FRAG-C1", 10.0, 20.0, true); // Стеллаж с мягкими полками для хрупкого

    Warehouse local_point("Пункт выдачи");
    local_point.add_rack("PVZ-1", 10.0, 20.0, true);

    std::cout << "--- 1. ПРЕЦЕДЕНТ: ПРИЕМКА И АВТО-РАСПРЕДЕЛЕНИЕ ПО СТЕЛЛАЖАМ ---\n";
    central_hub.add_item(new StandardItem("A-101", "Холодильник", "Бытовая техника", 0.8, 2.0, 0.7));
    central_hub.add_item(new FragileItem("GL-501", "Люстра хрустальная", "Освещение", 0.5, 0.5, 0.5, 25.0, true));
    central_hub.add_item(new PerishableItem("ML-202", "Молоко 3.2%", "Продукты", 0.2, 0.3, 0.2, 4.0, 10));

    std::cout << "\n--- 2. ПРЕЦЕДЕНТ: ПОИСК МЕСТОПОЛОЖЕНИЯ ТОВАРА ---\n";
    std::cout << "Где люстра GL-501? -> " << central_hub.find_item_location("GL-501") << "\n";
    std::cout << "Где молоко ML-202? -> " << central_hub.find_item_location("ML-202") << "\n\n";

    central_hub.print_inventory();

    std::cout << "--- 3. ПРЕЦЕДЕНТ: ПЕРЕМЕЩЕНИЕ НА ДРУГОЙ СКЛАД ---\n";
    transfer_item(central_hub, local_point, "GL-501");
    std::cout << "Где теперь люстра GL-501? -> " << local_point.find_item_location("GL-501") << "\n\n";

    local_point.print_inventory();

    return 0;
}
