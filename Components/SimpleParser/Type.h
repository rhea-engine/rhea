/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef SIMPLEPARSER_TYPE_H
#define SIMPLEPARSER_TYPE_H

#include <string>
#include <unordered_map>
#include <map>
#include <functional>

namespace simpleparser
{
	class Method;
	class Variant;

	class Type
	{
	public:
		enum class BaseType
		{
			NONE,
			BOOL,
			INT,
			FLOAT,
			PTR,
			STRING,
			ARRAY,
			OBJECT
		};

		struct Property
		{
			Type* type;
			std::string setter;
			std::string getter;
		};

		typedef std::function<Variant* (std::string, std::string)> CreatorFunc;
		Type(std::string name, CreatorFunc factory) :
			Type(BaseType::OBJECT, name, factory)
		{}
		Type(BaseType base, std::string name, CreatorFunc factory) :
			m_base(base),
			m_name(name),
			m_parent(nullptr),
			m_factory(factory)
		{
			m_types[name] = this;
		}
		static Type* Register(std::string name, CreatorFunc factory);

		// register an additional type name for a Type
		// Note: this is proably only useful in creation
		//		 a search would return the real type
		template <class T>
		static void registerType(std::string URI)
		{
			if (m_types.find(URI) != m_types.end())
				return;
			m_types[URI] = T::staticType();
		}

		// get name of type
		const std::string& getName() const noexcept { return m_name; }

		// register a new property with the given type
		void registerProperty(std::string name, Type* unit_type, std::string setter, std::string getter);

		// lookup a property type with a given name
		Type* getPropertyType(std::string& name);

		// get all properties
		std::unordered_map<std::string, Property*> getProperties() { return m_properties; }

		// register a new method with the given type
		void registerMethod(std::string name, Method* method);
		
		template<class M>
		void registerMethod(std::string name, M method);

		// get a method 
		Method* getMethod(std::string name) { return m_methods[name]; }

		// type database

		// creation
		static Variant* create(std::string basename, std::string type_name);

		template<typename T>
		static T* create(std::string basename) {
			Type* t = T::staticType();
			if (t)
				return (T*)(t->m_factory(basename, t->getName()));
			else
				return nullptr;
		}

		static Type* get(BaseType t);
		static Type* get(const std::string& type_name);

		// Optional lookup for data-driven callers. Unlike get(), an unknown
		// type consistently returns nullptr in both Debug and Release builds.
		static Type* find(const std::string& type_name) {
			const auto it = m_types.find(type_name);
			return it != m_types.end() ? it->second : nullptr;
		}

		Type* getParent() { return m_parent; }
		void setParent(Type* parentType) { m_parent = parentType; }

		friend class Variant;

	protected:
		BaseType m_base;
		std::string m_name;
		std::unordered_map<std::string, Property*> m_properties;
		CreatorFunc m_factory;
		std::unordered_map<std::string, Method*> m_methods;
		Type* m_parent;

		// type database
		static std::unordered_map<std::string, Type*> m_types;
		static std::map<BaseType, Type*> m_base_types;		
	};
}

// A reflected root has no parent type, even when it derives from Variant in C++.
#define RECLASS_ROOT(_MeClass, _URI)  \
    public: \
static simpleparser::Type* staticType(simpleparser::Type* newType = nullptr) { \
    static simpleparser::Type* _static_type = nullptr; \
    if (!_static_type && !newType) { \
        newType = simpleparser::Type::Register(_URI, _MeClass::createType); \
        newType->setParent(nullptr); \
        _static_type = newType; \
        _MeClass::initializeType(_static_type); \
    } \
    return _static_type; \
} \
static void _register_ ## _MeClass() { _MeClass::staticType(); } \
static _MeClass* createType(std::string name, std::string type) { \
    return new _MeClass(name, type); \
} \
_MeClass(std::string name) : _MeClass(name, _URI) {} \
private:


#define RECLASS(_MeClass, _Inherit, _URI)  \
	public: \
static simpleparser::Type* staticType(simpleparser::Type* newType = nullptr) { \
	static simpleparser::Type* _static_type = nullptr; \
	if (!_static_type) { \
		if (!newType) {                                              \
            simpleparser::Type* parent = _Inherit::staticType();     \
            newType = simpleparser::Type::Register(_URI, _MeClass::createType); \
            newType->setParent(parent);                              \
            _static_type = newType;                                  \
            if (&_MeClass::initializeType != &_Inherit::initializeType) { \
                _MeClass::initializeType(_static_type);              \
            }                                                       \
        }  \
	} \
	return _static_type; \
} \
static void _register_ ## _MeClass() { _MeClass::staticType(); } \
 \
static Component* createType(std::string name, std::string type) \
{ \
	Component* ret = (Component*)new _MeClass(name, type); \
	return ret; \
} \
 \
_MeClass(std::string name) : \
  _MeClass(name, _URI) {} \
 \
private: \


#define RECLASS_VIRTUAL(_MeClass, _Inherit, _URI)  \
	public: \
static simpleparser::Type* staticType(simpleparser::Type* newType = nullptr) { \
	static simpleparser::Type* _static_type = nullptr; \
	if (!_static_type) { \
		if (!newType) {                                              \
            simpleparser::Type* parent = _Inherit::staticType();     \
            newType = simpleparser::Type::Register(_URI, _MeClass::createType); \
            newType->setParent(parent);                              \
            _static_type = newType;                                  \
            if (&_MeClass::initializeType != &_Inherit::initializeType) { \
                _MeClass::initializeType(_static_type);              \
            }                                                       \
        }  \
	} \
	return _static_type; \
} \
static void _register_ ## _MeClass() { _MeClass::staticType(); } \
 \
private: \


#define MECLASS(_MeClass, _Inherit)  \
	public: \
static simpleparser::Type* staticType(simpleparser::Type* newType = nullptr) { \
	static simpleparser::Type* _static_type = nullptr; \
	if (!_static_type) { \
		if (!newType) {                                              \
            simpleparser::Type* parent = _Inherit::staticType();     \
            newType = simpleparser::Type::Register(#_MeClass, _MeClass::createType); \
            newType->setParent(parent);                              \
            _static_type = newType;                                  \
            if (&_MeClass::initializeType != &_Inherit::initializeType) { \
                _MeClass::initializeType(_static_type);              \
            }                                                       \
        }  \
	} \
	return _static_type; \
} \
static void _register_ ## _MeClass() { _MeClass::staticType(); } \
 \
static Component* createType(std::string name, std::string type) \
{ \
	Component* ret = (Component*)new _MeClass(name, type); \
	return ret; \
} \
 \
private: \

#define MECLASS_VIRTUAL(_MeClass, _Inherit)  \
	public: \
static simpleparser::Type* staticType(simpleparser::Type* newType = nullptr) { \
	static simpleparser::Type* _static_type = nullptr; \
	if (!_static_type) { \
		if (!newType) {                                              \
            simpleparser::Type* parent = _Inherit::staticType();     \
            newType = simpleparser::Type::Register(#_MeClass, _MeClass::createType); \
            newType->setParent(parent);                              \
            _static_type = newType;                                  \
            if (&_MeClass::initializeType != &_Inherit::initializeType) { \
                _MeClass::initializeType(_static_type);              \
            }                                                       \
        }  \
	} \
	return _static_type; \
} \
static void _register_ ## _MeClass() { _MeClass::staticType(); } \
 \
private: \

#define RE_JOIN2(a,b) a##b
#define RE_JOIN(a,b) RE_JOIN2(a,b)

#define REPROPERTY(...) \
    [[maybe_unused]] static constexpr int RE_JOIN(__reproperty_, __LINE__) = 0

#define REENUM(...) \
	[[maybe_unused]] static constexpr int RE_JOIN(__reenum_, __LINE__) = 0

#define RESTRUCT(...) \
    [[maybe_unused]] static constexpr int RE_JOIN(__restruct_, __LINE__) = 0

#endif // !SIMPLEPARSER_TYPE_H
