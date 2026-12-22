#pragma once

#include "json.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

using json = nlohmann::json;

namespace glm {

  // Vectors
  template<length_t L, typename T, qualifier Q>
  void to_json(json& j, const vec<L, T, Q>& v) {
    j = json::array();

    for (length_t i = 0; i < L; i++)
      j.push_back(v[i]);
  }

  template<length_t L, typename T, qualifier Q>
  void from_json(const json& j, vec<L, T, Q>& v) {
    for (length_t i = 0; i < L; i++)
      v[i] = j.at(i).get<T>();
  }

  // Matrices
  template<length_t C, length_t R, typename T, qualifier Q>
  void to_json(json& j, const mat<C, R, T, Q>& m) {
    j = json::array();

    for (length_t c = 0; c < C; c++)
      j.push_back(m[c]);
  }

  template<length_t C, length_t R, typename T, qualifier Q>
  void from_json(const json& j, mat<C, R, T, Q>& m) {
    for (length_t c = 0; c < C; c++)
      m[c] = j.at(c).get<vec<R, T, Q>>();
  }

  // Quaternions
  template<typename T, qualifier Q>
  void to_json(json& j, const qua<T, Q>& q) {
    j = {
      {"w", q.w},
      {"x", q.x},
      {"y", q.y},
      {"z", q.z}
    };
  }

  template<typename T, qualifier Q>
  void from_json(const json& j, qua<T, Q>& q) {
    q.w = j.at("w").get<T>();
    q.x = j.at("x").get<T>();
    q.y = j.at("y").get<T>();
    q.z = j.at("z").get<T>();
  }

}
