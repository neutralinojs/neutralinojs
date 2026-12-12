#ifndef NEU_ROUTER_H
#define NEU_ROUTER_H

#include <string>
#include <map>

#include <websocketpp/server.hpp>

#include "lib/json/json.hpp"
#include "errors.h"
#include "api/fs/fs.h"

using namespace std;
using json = nlohmann::json;

namespace router {

typedef json (*NativeMethod)(const json &);

struct Response {
    websocketpp::http::status_code::value status = websocketpp::http::status_code::ok;
    string contentType = "application/octet-stream";
    string data;
    map<string, string> headers;
};

struct NativeMessage {
    string id;
    string method;
    string accessToken;
    json data;
};

struct NativeMessageHash {
    size_t operator()(const NativeMessage &msg) const {
        return hash<string>()(msg.id) ^ hash<string>()(msg.method) ^ hash<string>()(msg.accessToken) ^ hash<string>()(msg.data.dump());
    }
};

inline bool operator==(const NativeMessage &lhs, const NativeMessage &rhs) {
    return lhs.id == rhs.id && lhs.method == rhs.method && lhs.accessToken == rhs.accessToken && lhs.data == rhs.data;
}

router::Response serve(string path);
router::NativeMessage executeNativeMethod(const router::NativeMessage &request);
router::Response getAsset(string path, const string &prependData = "", const fs::FileReaderOptions &fileReaderOptions = {});
map<string, router::NativeMethod> getMethodMap();
errors::StatusCode mountPath(string &path, string &target);
bool isMounted(const string &path);
bool unmountPath(string &path);
map<string, string> getMounts();

} // namespace router

#endif // #define NEU_ROUTER_H
