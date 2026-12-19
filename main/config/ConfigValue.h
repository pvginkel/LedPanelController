#pragma once

#include <string>
#include <utility>
#include <vector>

// One value of the device configuration's JSON, as the pure logic reads it. The Application adapts
// cJSON to it, and the tests build it by hand. Null reads as missing, as an absent field does. A
// string is a string, for the easter eggs' sets; what cJSON has besides, which no valid JSON gives
// it, is other.
class ConfigValue {
public:
    enum class Kind { MISSING, NUMBER, BOOL, STRING, OBJECT, ARRAY, OTHER };

    using Member = std::pair<std::string, ConfigValue>;

private:
    Kind _kind = Kind::MISSING;
    double _number{};
    bool _bool{};
    std::string _string;
    // An object's member names, in the order of their values. An array has its items in _values.
    std::vector<std::string> _names;
    std::vector<ConfigValue> _values;

public:
    static ConfigValue missing() { return {}; }
    static ConfigValue number(double number);
    static ConfigValue boolean(bool value);
    static ConfigValue string(std::string value);
    static ConfigValue object(const std::vector<Member>& members);
    static ConfigValue array(std::vector<ConfigValue> items);
    static ConfigValue other();

    Kind kind() const { return _kind; }
    bool is_missing() const { return _kind == Kind::MISSING; }

    double as_number() const { return _number; }
    bool as_bool() const { return _bool; }
    const std::string& as_string() const { return _string; }

    // An object's member by its name: missing when the object has none, or this is no object.
    const ConfigValue& get(const std::string& name) const;

    // An array's items: none when this is no array.
    const std::vector<ConfigValue>& items() const;

    // Adds a member to an object, for the adapter that builds one member at a time.
    void add(std::string name, ConfigValue value);

    // Adds an item to an array, for the adapter that builds one item at a time.
    void push(ConfigValue item);
};
