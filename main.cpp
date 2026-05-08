#include<iostream>
#include<bitset>
#include<queue>
#include<array>
#include<unordered_map>
#include<cstddef>



struct vec3 {
	float x, y, z;
};
struct quat {
	vec3 row[3];
};

//Entity, an entity is an id
using Entity = std::uint32_t;//无符号整数，32位，4字节
const Entity MAX_ENTITES = 5000;

//Component, is the data of an eneity
struct Transform
{
	vec3 postion;
	vec3 scale;
	quat rotation;
};

using Component_Type = std::uint8_t;//8位，1字节
const Component_Type MAX_COMPONENTS = 32;

using Signature = std::bitset<MAX_COMPONENTS>;//用bitset表示每个entity的每个组件状态（1有，0无）


//the manager of all data前期工作，未涉及system运行时
class Entity_Manager {
private:
	std::queue<Entity> mAvailable_Entites{};//未活动中的entity，m refer it is a member variable
	std::array<Signature, MAX_ENTITES> mSignatures{};
	std::uint32_t mLiving_Entity_Count{};//活动中的entity数量
public:
	Entity_Manager() {
		for (Entity id = 0;id < MAX_ENTITES;++id) {
			mAvailable_Entites.push(id);
		}
	}
	Entity Creat_Entity() {
		Entity id = mAvailable_Entites.front();//！！！直接根据列首创建，不特殊！！！
		mAvailable_Entites.pop();//删除queue的首元素
		++mLiving_Entity_Count;
		return id;
	}
	void Destroy_Entity(Entity id) {
		mSignatures[id].reset();//reset 清零化
		mAvailable_Entites.push(id);
		--mLiving_Entity_Count;
	}
	void Set_Signature(Entity id , Signature signature) {
		mSignatures[id] = signature;
	}
	Signature Get_Signature(Entity id) {
		return mSignatures[id];
	}
};

class IComponent_Array {
public:
	virtual ~IComponent_Array() = default;
	virtual void Destory_Entity(Entity id) = 0;//纯虚函数必须由子类override
};

template<typename T>
class Compont_Array :public ICompont_Array {
private:
	std::array<T, MAX_ENTITES> mComponent_Array;
	size_t mSize;
	std::unordered_map<Entity, size_t> mEntity_to_Index;//hash table 查找时间复杂度为O(1)
	std::unordered_map<size_t, Entity> mIndex_to_Entity;
public:
	void Insert_Data(Entity entity, T component) {
		size_t new_index = mSize;
		mEntity_to_Index[entity] = new_index;
		mIndex_to_Entity[new_index] = entity;
		mComponent_Array[new_index] = component;
		++mSize;
	}
	void Remove_Data(Entity entity) {

	}

};