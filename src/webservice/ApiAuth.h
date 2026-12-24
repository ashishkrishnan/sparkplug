#ifndef API_AUTH_H
#define API_AUTH_H

#include <Arduino.h>
#include <string.h>

class ApiAuth {
public:
    static bool isEnabled(const char *token) {
        return token != nullptr && token[0] != '\0';
    }

    static bool isAuthorized(const char *token, const String &authorizationHeader, const String &tokenParameter) {
        if (!isEnabled(token)) return true;

        const char *header = authorizationHeader.c_str();
        if (strncmp(header, "Bearer ", 7) == 0 && matches(token, header + 7)) return true;

        return matches(token, tokenParameter.c_str());
    }

private:
    static bool matches(const char *expected, const char *given) {
        size_t expectedLength = strlen(expected);
        size_t givenLength = strlen(given);

        unsigned char difference = (unsigned char) (expectedLength ^ givenLength);
        for (size_t i = 0; i < givenLength; i++) {
            difference |= (unsigned char) (given[i] ^ expected[i % expectedLength]);
        }
        return difference == 0 && expectedLength == givenLength;
    }
};

#endif //API_AUTH_H
