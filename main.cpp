#include<iostream>
#include<bitset>
#include<queue>
#include<array>
#include<unordered_map>
#include<cstddef>
#include<set>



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

// one component is one property of a entity,like velocity, accelerate,coordinate
using Component_Type = std::uint8_t;//8位，1字节，就是一个属性的编号，用来索引signature的，比如velocity对应1，就是signature[1]
const Component_Type MAX_COMPONENTS = 32;

//signature of the component status 
using Signature = std::bitset<MAX_COMPONENTS>;//用bitset表示每个entity的每个组件状态（1有，0无）


//the manager of all data前期工作，未涉及system运行时
class Entity_Manager {

private:
	std::queue<Entity> mAvailable_Entites{};//未活动中的entity，m refer it is a member variable,或者说待处理单位
	std::array<Signature, MAX_ENTITES> mSignatures{};// the component signature of every entity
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
		mAvailable_Entites.push(id);//重新加入待处理单位
		--mLiving_Entity_Count;
	}
	
	void Set_Signature(Entity id , Signature signature) {
		mSignatures[id] = signature;
	}

	Signature Get_Signature(Entity id) {
		return mSignatures[id];
	}
};


//every enetity's one certain component array
class IComponent_Array {
public:
	virtual ~IComponent_Array() = default;
	virtual void Destory_Entity(Entity id) = 0;//纯虚函数必须由子类override
};

// T is the type of component ,class template cannot creat object
template<typename T>
class Compont_Array :public ICompont_Array {

private:
	std::array<T, MAX_ENTITES> mComponent_Array;
	size_t mSize;//sizet is the array subscript standard type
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
		//保证数据紧凑，删除一个entity后，最后一个entity的数据移动到被删除的位置

		//update component array
		size_t index_of_removed_entity = mEntity_to_Index[entity];
		size_t index_of_last_element = mSize - 1;
		mComponent_Array[index_of_removed_entity] = mComponent_Array[index_of_last_element];
		//update the two maps
		Entity entity_of_last_element = mIndex_to_Entity[index_of_last_element];
		mEntity_to_Index[entity_of_last_element] = index_of_removed_entity;
		mIndex_to_Entity[index_of_removed_entity] = entity_of_last_element;
		mEntity_to_Index.erase(entity);
		mIndex_to_Entity.erase(index_of_last_element);

		--mSize;
	}

	T& Get_Data(Entity entity) {
		return mComponent_Array[mEntity_to_Index[entity]];
	}

	void Destory_Entity(Entity entity) override {
		if (mEntity_to_Index.find(entity) != mEntity_to_Index.end()) {
			Remove_Data(entity);
		}
	}
};



class Component_Manager {

private:

	Component_Type mNext_Component_Type{};//{}是现代c++初始化值作用，相当于mNext_Component_Type=0

	std::unordered_map<const char*, Component_Type> mComponent_Types{};//名字去对应编号(signature的索引)
	//用名字索引component array 指针
	std::unordered_map<const char*, std::shared_ptr<IComponent_Array>> mComponent_Arrays{};//名字对应数据容器

	//根据componrnt类型名称返回component array 指针
	template<typename T>// T is the conponent type
	std::shared_ptr<Compont_Array<T>> Get_Component_Array() {
		const char* type_name = typeid(T).name();
		return std::static_pointer_cast<Compont_Array<T>>(mComponent_Arrays[type_name]);
	}

public:

	template<typename T>
	void Register_Component() {
		const char* type_name = typeid(T).name();
		mComponent_Types.insert({ type_name,mNext_Component_Type });
		mComponent_Arrays.insert({ type_name,std::make_shared<Compont_Array<T>>() });//()是调用构造函数，创建对象
		++mNext_Component_Type;
	}

	template<typename T>
	Component_Type Get_Component_Type() {
		const char* type_name = typeid(T).name();
		return mComponent_Types[type_name];
	}
	template<typename T>
	void Add_Component(Entity entity, T component) {
		
		Get_Component_Array<T>()->Insert_Data(entity, component);
	}
	template<typename T>
	void Remove_Component(Entity entity) {
		Get_Component_Array<T>()->Remove_Data(eneity);
	}
	template<typename T>
	T& Get_Component(Entity entity) {
		return Get_Component_Array<T>()->Get_Data(enetity);
	}
	void Entity_Destroyed(Entity entity) {
		for (auto const& pair : mComponent_Arrays) {
			auto const& component = pair.second;
			component->Destory_Entity(entity);
		}
	}
};

//System
class System {
public:
	std::set<Entity> mEntities;//if trying to isert when it's already in,it does nothing.that's the reason use set rather than list
};

class System_Manager {
private:
	std::unordered_map<const char*, Signature> mSignatures{};
	std::unordered_map<const char*, std::shared_ptr<System>> mSystems{};
public:
	template<typename T>
	std::shared_ptr<T> Register_System() {
		const char* thetypename = typeid(T).name();
		auto system = std::make_shared<T>();
		mSystems.insert({ thetypename,system });
		return system;
	}
	
	template<typename T>
	void Set_Signature(Signature signature) {
		const char* thetypename = typeid(T).name();
		mSignatures.insert({ thetypename,signature });
	}
	void Destroyed_Entity(Entity entity) {
		for (auto const& pair : mSystems) {
			auto system = pair.second;
			system->mEntities.erase(entity);
		}
	}
	void Entity_Signature_Changed(Entity entity, Signature entitysignature) {
		for (auto const& pair : mSystems) {
			auto& type = pair.first;
			auto& system = pair.second;
			auto& systemsignature = mSignatures[type];
			//位与运算 全一才为1 对于bitset很好用
			if ((entitysignature & systemsignature)==systemsignature) {
				system->mEntities.insert(entity);
			}
			else {
				system->mEntities.erase(entity);
			}
		}
	}
};
//the coordinator
class coordinator {

private:
	std::unique_ptr<Entity_Manager> mEntity_Manager;
	std::unique_ptr<Component_Manager> mComponent_Manager;
	std::unique_ptr<System_Manager> mSystem_Manager;
public:
	void Init() {
		mEntity_Manager = std::make_unique<Entity_Manager>();
		mComponent_Manager = std::make_unique<Component_Manager>();
		mSystem_Manager = std::make_unique<System_Manager>();

	}
	//method for Entity
	Entity Creat_Entity() {
		mEntity_Manager->Creat_Entity();
	}
	void Destory_Entity(Entity entity) {
		mEntity_Manager->Destroy_Entity(entity);
		mComponent_Manager->Entity_Destroyed(entity);
		mSystem_Manager->Destroyed_Entity(entity);
	}
	//method for comsponent
	 template<typename T>
	 void Register_Component() {
		 mComponent_Manager->Register_Component<T>();
	 }
	 template<typename T>
	 void Add_Component(Entity entity, T component) {
		 mComponent_Manager->Add_Component<T>(entity, component);
		 auto signature = mEntity_Manager->Get_Signature(entity);
		 signature.set(mComponent_Manager->Get_Component_Type<T>(), true);
		 mEntity_Manager->Set_Signature(entity, signature);
		 mSystem_Manager->Entity_Signature_Changed(entity, signature);
	 }
	 template<typename T>
	 void Remove_Component(Entity entity) {
		 mComponent_Manager->Remove_Component<T>(entity);
		 auto signature = mEntity_Manager->Get_Signature(entity);
		 signature.set(mComponent_Manager->Get_Component_Type<T>(), false);
		 mEntity_Manager->Set_Signature(entity, signature);
		 mSystem_Manager->Entity_Signature_Changed(entity, signature);
	 }
	 template<typename T>
	 T& Get_Component(Entity entity) {
		 return mComponent_Manager->Get_Component<T>(entity);
	 }
	 template<typename T>
	 Component_Type Get_Component_Type() {
		 return mComponent_Manager->Get_Component_Type<T>();
	 }
	//method for system
	 template<typename T>
	 std::shared_ptr<T> Register_System() {
		 return mSystem_Manager->Register_System<T>();
	 }
	 template<typename T>
	 void System_Signature(Signature signature) {
		 mSystem_Manager->Set_Signature<T>(signature);
	 }
};

