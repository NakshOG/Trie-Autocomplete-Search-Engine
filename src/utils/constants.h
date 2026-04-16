#pragma once

namespace app {

inline constexpr int kServerPort = 8080; // server isi port pe bind hoga
inline constexpr const char* kServerHost = "0.0.0.0"; // sab interfaces pe listen krna hai
inline constexpr const char* kServerDisplayHost = "localhost"; // console me friendly url dikhane ke liye
inline constexpr const char* kIndexFilePath = "public/index.html"; // frontend entry file ka path

}  // namespace app
