#include "ConfigValue.h"

namespace {

const ConfigValue MISSING{};
const std::vector<ConfigValue> NO_ITEMS;

}  // namespace

ConfigValue ConfigValue::number(double number) {
    ConfigValue value;
    value._kind = Kind::NUMBER;
    value._number = number;
    return value;
}

ConfigValue ConfigValue::boolean(bool boolean) {
    ConfigValue value;
    value._kind = Kind::BOOL;
    value._bool = boolean;
    return value;
}

ConfigValue ConfigValue::string(std::string string) {
    ConfigValue value;
    value._kind = Kind::STRING;
    value._string = std::move(string);
    return value;
}

ConfigValue ConfigValue::object(const std::vector<Member>& members) {
    ConfigValue value;
    value._kind = Kind::OBJECT;
    for (const auto& [name, member] : members) {
        value.add(name, member);
    }
    return value;
}

ConfigValue ConfigValue::array(std::vector<ConfigValue> items) {
    ConfigValue value;
    value._kind = Kind::ARRAY;
    value._values = std::move(items);
    return value;
}

ConfigValue ConfigValue::other() {
    ConfigValue value;
    value._kind = Kind::OTHER;
    return value;
}

const ConfigValue& ConfigValue::get(const std::string& name) const {
    if (_kind == Kind::OBJECT) {
        for (size_t i = 0; i < _names.size(); i++) {
            if (_names[i] == name) {
                return _values[i];
            }
        }
    }

    return MISSING;
}

const std::vector<ConfigValue>& ConfigValue::items() const { return _kind == Kind::ARRAY ? _values : NO_ITEMS; }

void ConfigValue::add(std::string name, ConfigValue value) {
    _names.push_back(std::move(name));
    _values.push_back(std::move(value));
}

void ConfigValue::push(ConfigValue item) { _values.push_back(std::move(item)); }
