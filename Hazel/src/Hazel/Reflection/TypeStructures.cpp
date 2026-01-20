#include "hzpch.h"
#include "TypeStructures.h"

bool Hazel::Reflection::ClassInfoTest()
{
	static const ClassInfo cl = ClassInfo::Of<TestStruct>();

	static const ClassInfo ExpectedInfo
	{
		.Name = "TestStruct",
			.Size = 24,
			.Members = std::vector<Member>
		{
			{.Name = "i",	.Size = 4, .TypeName = "int",	.Type = Member::Data },
			{.Name = "f",	.Size = 4, .TypeName = "float",	.Type = Member::Data },
			{.Name = "ch", .Size = 1, .TypeName = "char",	.Type = Member::Data },
			{.Name = "pi", .Size = 8, .TypeName = "int*",	.Type = Member::Data },

			{.Name = "vfunc", .Size = 0, .TypeName = "void", .Type = Member::EType::Function },
			{.Name = "bfunc", .Size = 0, .TypeName = "bool", .Type = Member::EType::Function },
		}
	};

	return (cl == ExpectedInfo);
}
