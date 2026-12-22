#pragma once

#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <cstdint>
#include <string>
#include <tuple>
#include <limits>
#include <stdexcept>
#include "json.hpp"

using Entity = uint32_t;

class Registry 
{
private:
	Entity next_id = 1;
	std::unordered_map<std::type_index, std::unordered_map<Entity, std::shared_ptr<void>>> components;

public:
	std::unordered_map<std::string, Entity> entities;

	Entity createEntity(std::string name = "Entity") { 
		if (next_id == std::numeric_limits<Entity>::max()) throw std::runtime_error("Entity ID limit reached");
		Entity id = next_id++;
		std::string n;

		if (name == "Entity") n = "Entity_" + std::to_string(id);
		else n = name;

		while (entities.count(n)) n += "_" + std::to_string(id);
		entities.insert({n, id});
		return id; 
	}

	Entity restoreEntity(const std::string& name, Entity id)
	{
		if (name.empty() || entities.count(name) || id == 0 || id == std::numeric_limits<Entity>::max())
			throw std::runtime_error("Invalid scene entity: " + name);
		for (const auto& [existingName, existingId] : entities) {
			if (existingId == id) throw std::runtime_error("Duplicate entity ID in scene");
		}
		entities.emplace(name, id);
		if (id >= next_id) next_id = id + 1;
		return id;
	}

	void destroyEntity(Entity e)
	{
		for (auto& [type, storage] : components) storage.erase(e);
		for (auto it = entities.begin(); it != entities.end(); ++it) {
			if (it->second == e) {
				entities.erase(it);
				break;
			}
		}
	}

	bool exists(Entity e) const
	{
		for (const auto& [name, id] : entities)
			if (id == e) return true;
		return false;
	}

	template<typename T>
	void removeComponent(Entity e)
	{
		auto it = components.find(std::type_index(typeid(T)));
		if (it != components.end()) it->second.erase(e);
	}

	// adds a component to an entity
	template<typename T>
	void addComponent(Entity e, T component) 
	{
		components[std::type_index(typeid(T))][e] = std::make_shared<T>(component);
	}

	// returns a component of an entity
	template<typename T>
	T& get(Entity e)
	{
		return *std::static_pointer_cast<T>(components[std::type_index(typeid(T))].at(e));
	}

	// returns all entities with given components
	template<typename... Components>
	std::vector<Entity> view() 
	{
		std::vector<Entity> result;
		if constexpr(sizeof...(Components) == 0) return result;

		auto& first_map = components[std::type_index(typeid(std::tuple_element_t<0, std::tuple<Components...>>))];

		for (auto& [entity, comp] : first_map)
		{
			bool has_all = ((components[std::type_index(typeid(Components))].count(entity) > 0) && ...);
			if (has_all) result.push_back(entity);
		}

		return result;
	}

	// checks if an entity has a specific component
	template<typename T>
	bool has(Entity e)
	{
    auto it = components.find(std::type_index(typeid(T)));
    if (it == components.end()) return false;
    return it->second.count(e) > 0;
	}

};
