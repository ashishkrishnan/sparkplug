#include <Arduino.h>
#include "testing.h"
#include "../../src/webservice/ApiAuth.h"

TEST(auth_is_off_without_a_token_and_lets_everything_through) {
    CHECK(!ApiAuth::isEnabled(""));
    CHECK(ApiAuth::isAuthorized("", "", ""));
    CHECK(ApiAuth::isAuthorized("", "Bearer anything", "anything"));
}

TEST(auth_accepts_the_token_as_a_bearer_header) {
    CHECK(ApiAuth::isEnabled("s3cret"));
    CHECK(ApiAuth::isAuthorized("s3cret", "Bearer s3cret", ""));
}

TEST(auth_accepts_the_token_as_a_request_parameter) {
    CHECK(ApiAuth::isAuthorized("s3cret", "", "s3cret"));
}

TEST(auth_rejects_a_missing_or_wrong_token) {
    CHECK(!ApiAuth::isAuthorized("s3cret", "", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "Bearer wrong", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "", "wrong"));
    CHECK(!ApiAuth::isAuthorized("s3cret", "Bearer s3cre", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "Bearer s3cret1", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "", "s3cret1"));
}

TEST(auth_requires_the_bearer_scheme_in_the_header) {
    CHECK(!ApiAuth::isAuthorized("s3cret", "s3cret", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "Basic s3cret", ""));
    CHECK(!ApiAuth::isAuthorized("s3cret", "bearer s3cret", ""));
}
