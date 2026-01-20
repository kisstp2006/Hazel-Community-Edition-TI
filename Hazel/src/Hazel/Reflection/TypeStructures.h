#pragma once

#include "TypeDescriptor.h"

#include <string>
#include <vector>

namespace Hazel {
	namespace Reflection {

		struct Member
		{
			std::string Name;
			size_t Size;		// 0 if function

			std::string TypeName;

			enum EType
			{
				Function,
				Data
			} Type;

			bool operator==(const Member& other) const
			{
				return Name == other.Name
					&& Size == other.Size
					&& TypeName == other.TypeName
					&& Type == other.Type;
			}
		};

		struct ClassInfo
		{
			std::string Name;
			size_t Size;					// sizeof(T)

			std::vector<Member> Members;	// "described" members

			template<class T>
			static ClassInfo Of() requires (Type::Described<T>::value) // Type must be 'Described'
			{
				// Parse info using type Description

				ClassInfo info;
				using Descr = Type::Description<T>;

				info.Name = Descr::ClassName;
				info.Size = sizeof(T);

				for (const std::string_view& memberName : Descr::MemberNames)
				{
					const bool isFunction = *Descr::IsFunctionByName(memberName);
					const auto typeName = *Descr::GetTypeNameByName(memberName);

					std::string nameStr(memberName);
					std::string typeStr(typeName.data(), typeName.size());

					info.Members.push_back(
						Member{
							.Name = nameStr,
							.Size = *Descr::GetMemberSizeByName(memberName) * !isFunction,
							.TypeName = typeStr,
							.Type = isFunction ? Member::Function : Member::Data
						});
				}

				return info;
			}

			bool operator==(const ClassInfo& other) const
			{
				return Name == other.Name
					&& Size == other.Size
					&& Members == other.Members;
			}
		};
	} // namespace Reflection

	struct TestStruct
	{
		int i = 5;
		float f = 3.2f;
		char ch = 'c';
		int* pi = nullptr;

		inline void vfunc() {}
		inline bool bfunc() const { return true; }
	};

	namespace Type {
		DESCRIBED(TestStruct,
					&TestStruct::i,
					&TestStruct::f,
					&TestStruct::ch,
					&TestStruct::pi,
					&TestStruct::vfunc,
					&TestStruct::bfunc
		);
	} // namespace Type

	namespace Reflection {
		bool ClassInfoTest();
	} // namespace Reflection

} // namespace Hazel
