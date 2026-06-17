#include <app/common/config.hpp>
#include <app/common/log/log.h>

#include <filesystem>
#include <fstream>

using namespace overlay::app;

static std::string trim(std::string value)
{
    auto not_space = [](unsigned char c) { return !std::isspace(c); };

    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());

    return value;
}

static std::string escape_config_string(const std::string& value)
{
    std::string out;
    out.reserve(value.size() + 8);

    for (char c : value)
    {
        switch (c)
        {
        case '\\': out += "\\\\"; break;
        case '"':  out += "\\\""; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:   out += c;      break;
        }
    }

    return out;
}

static std::string unescape_config_string(const std::string& value)
{
    std::string out;
    out.reserve(value.size());

    bool escape = false;
    for (char c : value)
    {
        if (escape)
        {
            switch (c)
            {
            case '\\': out += '\\'; break;
            case '"':  out += '"';  break;
            case 'n':  out += '\n'; break;
            case 'r':  out += '\r'; break;
            case 't':  out += '\t'; break;
            default:   out += c;    break;
            }

            escape = false;
            continue;
        }

        if (c == '\\')
        {
            escape = true;
            continue;
        }

        out += c;
    }

    if (escape)
        out += '\\';

    return out;
}

static bool parse_quoted_value(const std::string& raw, std::string& out)
{
    std::string value = trim(raw);

    if (value.size() < 2 || value.front() != '"' || value.back() != '"')
        return false;

    out = unescape_config_string(value.substr(1, value.size() - 2));
    return true;
}

config overlay::app::config_;

config::config()
{}

void config::save_to_file(const char* filename)
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    std::ofstream file(filename);

    if (!file.is_open())
    {
        logger::warning("failed to open file: %s", filename);
        return;
    }

    for (const auto& [category, options] : _settings_loadtime)
    {
        file << "[" << category << "]\n";

        for (const auto& [key, value] : options)
        {
            if (_settings_runtime[category][key])
            {
                variable* runtime_variable = _settings_runtime[category][key];

                if (runtime_variable)
                {
                    file << key << "=\"" << escape_config_string(runtime_variable->to_string()) << "\"\n";
                }

                continue;
            }

            file << key << "=\"" << escape_config_string(value->to_string()) << "\"\n";
        }

        file << "\n";
    }
}

void config::load_from_stream(std::istream& stream)
{
    std::string line;
    while (std::getline(stream, line))
    {
        line = trim(line);

        if (line.empty())
            continue;

        if (line.starts_with('[') && line.ends_with(']'))
        {
            _current_category_name = line.substr(1, line.size() - 2);
            continue;
        }

        size_t delimiter_pos = line.find('=');
        if (delimiter_pos == std::string::npos)
            continue;

        std::string key = trim(line.substr(0, delimiter_pos));
        std::string raw_value = trim(line.substr(delimiter_pos + 1));
        std::string value;

        if (!parse_quoted_value(raw_value, value))
            value = raw_value;

        if (value.find('.') != std::string::npos &&
            std::all_of(value.begin(), value.end(), [](unsigned char c)
                {
                    return std::isdigit(c) || c == '.';
                }))
        {
            _settings_loadtime[_current_category_name][key] = create_variable<variable_float>(value);
        }
        else if (!value.empty() &&
            std::all_of(value.begin(), value.end(), [](unsigned char c)
                {
                    return std::isdigit(c);
                }))
        {
            _settings_loadtime[_current_category_name][key] = create_variable<variable_int>(value);
        }
        else
        {
            _settings_loadtime[_current_category_name][key] = create_variable<variable_string>(value);
        }

        if (_settings_loadtime[_current_category_name][key] &&
            _settings_runtime[_current_category_name][key])
        {
            _settings_runtime[_current_category_name][key]->from_string(value);
        }
    }
}

void config::load_from_file(const char* filename)
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);

    std::ifstream file(filename);
    if (!file.is_open())
        return;

    load_from_stream(file);
}

void config::load_from_buffer(std::string_view buffer)
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);

    std::istringstream stream{ std::string(buffer) };
    load_from_stream(stream);
}

void config::add_variable(const char* category, const char* key, variable* variable)
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    std::shared_ptr<config::variable>& current = _settings_loadtime[category][key];

    if (current)
    {
        variable->from_string(current->to_string());
    }
    else
    {
        _settings_loadtime[category][key] = create_variable<variable_string>(variable->to_string());
    }

    _settings_runtime[category][key] = variable;
}

void config::remove_variable(const char* category, const char* key)
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    _settings_loadtime[category].erase(key);
    _settings_runtime[category].erase(key);
}

template <typename T>
std::shared_ptr<config::variable> config::create_variable(const std::string& value)
{
    auto var = std::make_unique<T>();
    var->from_string(value);
    return var;
}