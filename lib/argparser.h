#pragma once

#define GENERATE_VECTOR(type) \
struct Vector##type { \
    size_t capacity; \
    size_t size; \
    type* data = nullptr; \
}; \
\
void PushBack(Vector##type& vector, const type& x); \
Vector##type CreateVector##type(); \
void DestroyVector(Vector##type& vector);

#define GENERATE_DEFAULT_VALIDATOR(type) \
bool DefaultValidator(type);

#define GENERATE_ADD_ARGUMENT_GET_REPEATED(type, pointer_type, validator_type) \
GENERATE_DEFAULT_VALIDATOR(validator_type) \
void AddArgument( \
    ArgumentParser& parser, \
    const char* short_name, \
    const char* long_name, \
    pointer_type p_value, \
    const char* name, \
    Nargs nargs = Nargs::kNargsOptional, \
    bool (*validator)(validator_type) = DefaultValidator, \
    const char* error_message = "" \
); \
\
void AddArgument( \
    ArgumentParser& parser, \
    pointer_type p_value, \
    const char* name, \
    Nargs nargs = Nargs::kNargsOptional, \
    bool (*validator)(validator_type) = DefaultValidator, \
    const char* error_message = "" \
); \
\
bool GetRepeated( \
    ArgumentParser& parser, \
    const char* name, \
    int i, \
    pointer_type p_value \
);


namespace nargparse {
    const size_t kDefaultMaxArgLen = 128;

    enum Nargs{
        kNargsOneOrMore,
        kNargsZeroOrMore,
        kNargsRequired,
        kNargsOptional
    };

    enum class ArgumentType {
        kBool,
        kInt,
        kFloat,
        kString,
        kHelp
    };

    union ArgValue {
        int int_value;
        float float_value;
        char* string_value;
    };

    GENERATE_VECTOR(ArgValue)

    struct Argument {
        VectorArgValue values;
        const char* name = nullptr;
        const char* short_name = nullptr;
        const char* long_name = nullptr;
        const char* error_message = nullptr;
        union {
            bool* external_flag;
            int* external_int;
            float* external_float;
            char* external_string;
        };
        union {
            bool (*validator_flag)(const bool&);
            bool (*validator_int)(const int&);
            bool (*validator_float)(const float&);
            bool (*validator_string)(const char* const&);
        };
        ArgumentType value_type;
        Nargs nargs = Nargs::kNargsOptional;
    };

    GENERATE_VECTOR(Argument)

    struct ArgumentParser {
        VectorArgument args;
        size_t max_arg_len;
        const char* name;
        char* program_name;
    };

    ArgumentParser CreateParser(const char* name, size_t max_arg_len = kDefaultMaxArgLen);

    void FreeParser(ArgumentParser& parser);

    bool Parse(ArgumentParser& parser, size_t argc, void* argv);

    void AddFlag(
        ArgumentParser& parser,
        const char* short_name,
        const char* long_name,
        bool* flag,
        const char* name,
        bool default_value = false
    );

    GENERATE_DEFAULT_VALIDATOR(const bool&)

    GENERATE_ADD_ARGUMENT_GET_REPEATED(int, int*, const int&)
    GENERATE_ADD_ARGUMENT_GET_REPEATED(float, float*, const float&)
    GENERATE_ADD_ARGUMENT_GET_REPEATED(char, void*, const char* const&)

    size_t GetRepeatedCount(ArgumentParser& parser, const char* name);

    void AddHelp(ArgumentParser& parser);

    void PrintHelp(ArgumentParser& parser);
}