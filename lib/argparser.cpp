#include "argparser.h"
#include <iostream>
#include <cstring>
#include <cctype>

#define GENERATE_VECTOR_DEFINITION(type) \
void PushBack(Vector##type& vector, const type& x) { \
    if (vector.size == vector.capacity) { \
        vector.capacity *= 2; \
        type* tmp = new type[2 * vector.capacity]; \
        for (size_t i = 0; i < vector.size; ++i) { \
            tmp[i] = vector.data[i]; \
        } \
        delete[] vector.data; \
        vector.data = tmp; \
    } \
    vector.data[vector.size++] = x; \
} \
Vector##type CreateVector##type() { \
    Vector##type vector {1, 0, new type[1]}; \
    return vector; \
} \
void DestroyVector(Vector##type& vector) { \
    delete[] vector.data; \
}

#define GENERATE_DEFAULT_VALIDATOR_DEFINITION(type) \
bool DefaultValidator(type) { \
    return true; \
}

#define GENERATE_ADD_ARGUMENT_GET_REPEATED_DEFINITION(type, pointer_type, type_name, validator_type, pointer) \
GENERATE_DEFAULT_VALIDATOR_DEFINITION(validator_type) \
void AddArgument( \
    ArgumentParser& parser, \
    const char* short_name, \
    const char* long_name, \
    pointer_type p_value, \
    const char* name, \
    Nargs nargs, \
    bool (*validator)(validator_type), \
    const char* error_message \
) { \
    Argument arg; \
    arg.values = CreateVectorArgValue(); \
    arg.name = name; \
    arg.short_name = short_name; \
    arg.long_name = long_name; \
    arg.error_message = error_message; \
    arg.external_##type_name = static_cast<type*>(p_value); \
    arg.validator_##type_name = validator; \
    arg.value_type = ParseType(#type); \
    arg.nargs = nargs; \
\
    PushBack(parser.args, arg); \
} \
\
void AddArgument( \
    ArgumentParser& parser, \
    pointer_type p_value, \
    const char* name, \
    Nargs nargs, \
    bool (*validator)(validator_type), \
    const char* error_message \
) { \
    AddArgument(parser, nullptr, nullptr, p_value, name, nargs, validator, error_message); \
} \
\
bool GetRepeated( \
    ArgumentParser& parser, \
    const char* name, \
    int i, \
    pointer_type p_value \
) { \
    Argument* arg = FindByName(parser.args, name); \
    if (arg == nullptr || arg->values.size <= i) { \
        return false; \
    } \
    type* pointer tmp = static_cast<type* pointer>(p_value); \
    *tmp = arg->values.data[i].type_name##_value; \
    return true; \
}

#define GENERATE_ASSING_VALUE(type) \
void AssignValue(type* to, type* from) { \
    *to = *from; \
}

#define GENERATE_ADD_VALUE(type, type_name, transform_func, address) \
type tmp = transform_func(value); \
if (!arg.validator_##type_name(tmp)) { \
    std::cerr << "Invalide value: \"" << value << "\" "; \
    if (arg.error_message != nullptr) { \
        std::cerr << arg.error_message; \
    } \
    std::cerr << std::endl; \
    return false; \
} \
\
if (arg.values.size == 1) { \
    AssignValue(address arg.external_##type_name, &tmp); \
} \
AssignValue(&arg.values.data[arg.values.size - 1].type_name##_value, &tmp);

namespace nargparse {
    GENERATE_VECTOR_DEFINITION(ArgValue);
    GENERATE_VECTOR_DEFINITION(Argument);

    void AssignValue(char** to, const char** from) {
        std::strcpy(*to, *from);
    }

    GENERATE_ASSING_VALUE(int)
    GENERATE_ASSING_VALUE(float)
    GENERATE_ASSING_VALUE(bool)

    ArgumentType ParseType(const char* type) {
        if (!std::strcmp(type, "int")) {
            return ArgumentType::kInt;
        } else if (!std::strcmp(type, "float")) {
            return ArgumentType::kFloat;
        }
        return ArgumentType::kString;
    }

    Argument* FindByName(const VectorArgument& vector, const char* name) {
        for (size_t i = 0; i < vector.size; ++i) {
            if (!std::strcmp(vector.data[i].name, name)) {
                return &vector.data[i];
            }
        }
        return nullptr;
    }

    Argument* FindByTag(const VectorArgument& vector, const char* tag) {
        for (size_t i = 0; i < vector.size; ++i) {
            if (vector.data[i].short_name != nullptr && !std::strcmp(vector.data[i].short_name, tag) || 
                vector.data[i].long_name != nullptr &&
                !std::strncmp(vector.data[i].long_name, tag, std::strlen(vector.data[i].long_name))
            ) {
                return &vector.data[i];
            }
        }
        return nullptr;
    }

    bool IsValidInt(const char* str) {
        if (str[0] == '-' || str[0] == '+') {
            ++str;
        }

        for (; *str != '\0'; ++str) {
            if (!std::isdigit(*str)) {
                return false;
            }
        }

        return true;
    }

    bool IsValidFloat(const char* str) {
        bool has_dot = false;

        if (str[0] == '-' || str[0] == '+') {
            ++str;
        }

        for (; *str != '\0'; ++str) {
            if (*str == '.') {
                if (has_dot) {
                    return false;
                }
                has_dot = true;
            } else if (!std::isdigit(*str)) {
                return false;
            }
        }

        return true;
    }

    bool AddValue(Argument& arg, const char* value, size_t max_arg_len) {
        if (std::strlen(value) >= max_arg_len) {
            std::cerr << "Argument: \"" << value << "\" is too long." << std::endl;
            return false;
        }
        PushBack(arg.values, ArgValue{});
        switch (arg.value_type) {
        case ArgumentType::kFloat : {
            if (!IsValidFloat(value)) {
                std::cerr << "Value \"" << value << "\" is not float." << std::endl;
                return false;
            }
            GENERATE_ADD_VALUE(float, float, std::atof, )
            break;
        }

        case ArgumentType::kInt : {
            if (!IsValidInt(value)) {
                std::cerr << "Value \"" << value << "\" is not int." << std::endl;
                return false;
            }
            GENERATE_ADD_VALUE(int, int, std::atoi, )
            break;
        }

        case ArgumentType::kString : {
            arg.values.data[arg.values.size - 1].string_value = new char[std::strlen(value) + 1];
            GENERATE_ADD_VALUE(const char*, string, , &)
            break;
        }
        default :
            break;
        }
        return true;
    }

    bool AddByTag(Argument* arg, size_t argc, const char* argv[], size_t& i, size_t max_arg_len) {
        if (arg == nullptr) {
            std::cerr << "Unknown argument: " << argv[i] << std::endl;
            return false;
        }

        if (arg->value_type == ArgumentType::kBool) {
            *arg->external_flag = true;
            return true;
        }

        if (!(arg->short_name != nullptr && !std::strcmp(arg->short_name, argv[i])) &&
            std::strlen(arg->long_name) != std::strlen(argv[i])
        ) {
            if (argv[i][std::strlen(arg->long_name)] != '=') {
                std::cerr << "Unknown argument: " << argv[i] << std::endl;
                return false;
            }
            return AddValue(*arg, argv[i] + std::strlen(arg->long_name) + 1, max_arg_len);
        }

        if (i + 1 == argc) {
            std::cerr << "No required argument." << std::endl;
            return false;
        }

        return AddValue(*arg, argv[++i], max_arg_len);
    }

    bool ValidateArguments(VectorArgument& args) {
        for (size_t i = 0; i < args.size; ++i) {
            if (args.data[i].value_type == ArgumentType::kBool ||
                args.data[i].value_type == ArgumentType::kHelp
            ) {
                continue;
            }

            if ((args.data[i].nargs == kNargsRequired || args.data[i].nargs == kNargsOptional) &&
                args.data[i].values.size > 1
            ) {
                std::cerr << "Too many arguments: " << args.data[i].name << std::endl;
                return false;
            } else if (
                (args.data[i].nargs == kNargsRequired || 
                args.data[i].nargs == kNargsOneOrMore) && 
                args.data[i].values.size == 0
            ) {
                std::cerr << "No required argument: " << args.data[i].name << std::endl;
                return false;
            }
        }

        return true;
    }

    bool AddUnspecifiedValue(ArgumentParser& parser, const char* value) {
        Argument* arg;
        for (int i = 0; i < parser.args.size; ++i) {
            arg = &parser.args.data[i];
            if (arg->short_name == nullptr && arg->long_name == nullptr &&
                (arg->nargs != Nargs::kNargsOptional && arg->nargs != Nargs::kNargsRequired ||
                arg->values.size == 0)
            ) {
                return AddValue(*arg, value, parser.max_arg_len);
            }
        }

        return false;
    }

    ArgumentParser CreateParser(const char* name, size_t max_arg_len) {
        ArgumentParser parser;
        parser.name = name;
        parser.program_name = nullptr;
        parser.max_arg_len = max_arg_len;
        parser.args = CreateVectorArgument();
        return parser;
    }

    void FreeParser(ArgumentParser& parser) {
        for (size_t i = 0; i < parser.args.size; ++i) {
            if (parser.args.data[i].value_type == ArgumentType::kString) {
                for (size_t j = 0; j < parser.args.data[i].values.size; ++j) {
                    delete[] parser.args.data[i].values.data[j].string_value;
                }
            }
            DestroyVector(parser.args.data[i].values);
        }
        DestroyVector(parser.args);
    }

    bool Parse(ArgumentParser& parser, size_t argc, void* void_p_argv) {
        const char** argv = static_cast<const char**>(void_p_argv);
        if (argc == 0 || argv == nullptr) {
            std::cerr << "No arguments passed to the parser." << std::endl;
            return false;
        }
        Argument* arg;
        parser.program_name = new char[std::strlen(argv[0]) + 1];
        AssignValue(&parser.program_name, &argv[0]);
        
        for (size_t i = 1; i < argc; ++i) {
            if (std::strlen(argv[i]) >= parser.max_arg_len) {
                std::cerr << "Argument: \"" << argv[i] << "\" is too long." << std::endl;
                return false;
            }

            if (std::strcmp(argv[i], "-h") == 0 || std::strcmp(argv[i], "--help") == 0) {
                if (FindByName(parser.args, "Help") == nullptr) {
                    std::cerr << "Unknown argument: " << argv[i] << std::endl;
                    return false;
                }
                PrintHelp(parser);
                continue;
            }

            arg = FindByTag(parser.args, argv[i]);
            if (arg != nullptr) {
                if (!AddByTag(arg, argc, argv, i, parser.max_arg_len)) {
                    return false;
                }
            } else {
                if (!AddUnspecifiedValue(parser, argv[i])) {
                    return false;
                }
            }
        }

        return ValidateArguments(parser.args);
    }

    void AddFlag(
        ArgumentParser& parser,
        const char* short_name,
        const char* long_name,
        bool* flag,
        const char* name,
        bool default_value
    ) {
        Argument arg;
        arg.name = name;
        arg.short_name = short_name;
        arg.long_name = long_name;
        arg.external_flag = flag;
        *arg.external_flag = default_value;
        arg.validator_flag = DefaultValidator;
        arg.value_type = ArgumentType::kBool;

        PushBack(parser.args, arg);
    }

    GENERATE_DEFAULT_VALIDATOR_DEFINITION(const bool&)

    GENERATE_ADD_ARGUMENT_GET_REPEATED_DEFINITION(int, int*, int, const int&,)
    GENERATE_ADD_ARGUMENT_GET_REPEATED_DEFINITION(float, float*, float, const float&,)
    GENERATE_ADD_ARGUMENT_GET_REPEATED_DEFINITION(char, void*, string, const char* const&, *)

    size_t GetRepeatedCount(ArgumentParser& parser, const char* name) {
        Argument* arg = FindByName(parser.args, name);
        if (arg == nullptr) {
            return 0;
        }
        return arg->values.size;
    }

    void AddHelp(ArgumentParser& parser) {
        Argument arg;
        arg.name = "Help";
        arg.short_name = "-h";
        arg.long_name = "--help";
        arg.value_type = ArgumentType::kHelp;
        
        PushBack(parser.args, arg);
    }

    void PrintHelp(ArgumentParser& parser) {
        std::cout << "Parser \"" << parser.name << "\" in program \"" << parser.program_name << "\".\n";
        std::cout << "Arguments:\n";
        for (size_t i = 0; i < parser.args.size; ++i) {
            Argument* arg = &parser.args.data[i];

            std::cout << '\t';
            if (arg->short_name != nullptr) {
                std::cout << arg->short_name << ' ';
            }
            if (arg->long_name != nullptr) {
                std::cout << arg->long_name;
            }
            std::cout << " : ";

            switch (arg->value_type) {
            case ArgumentType::kBool :
                std::cout << "Flag argument ";
                break;

            case ArgumentType::kFloat :
                std::cout << "Float argument ";
                break;

            case ArgumentType::kHelp :
                std::cout << "Print ";
                break;

            case ArgumentType::kInt :
                std::cout << "Integer argument ";
                break;

            case ArgumentType::kString :
                std::cout << "String argument ";
                break;
            }
            std::cout << arg->name << ' ';
            if (arg->error_message != nullptr) {
                std::cout << arg->error_message << ' ';
            }
            switch (arg->nargs) {
            case kNargsOptional:
                std::cout << "optional.\n";
                break;
            
            case kNargsRequired:
                std::cout << "required.\n";
                break;

            case kNargsOneOrMore:
                std::cout << "one or more.\n";
                break;

            case kNargsZeroOrMore:
                std::cout << "zero or more.\n";
                break;
            }
        }
        std::cout << std::endl;
    }
}