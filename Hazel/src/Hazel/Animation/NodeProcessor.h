#pragma once
#include "Animation.h"
#include "Skeleton.h"

#include "Hazel/Core/Identifier.h"
#include "Hazel/Core/UUID.h"

#include "choc/containers/choc_Value.h"

#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>

#include <string>
#include <string_view>

namespace Hazel::AnimationGraph {

	struct StreamWriter;

	struct NodeProcessor
	{

		inline static choc::value::Type Vec3Type = choc::value::Type::createArray<float>(3);
		inline static choc::value::Type QuatType = choc::value::Type::createArray<float>(4);

		inline static auto TransformType = [] {
			choc::value::Type type = choc::value::Type::createArray(Vec3Type, 1);
			type.addArrayElements(choc::value::Type::createFloat32(), 1);
			type.addArrayElements(QuatType, 1);
			return type;
		}();

		inline static auto BoneType = [] {
			choc::value::Type type = choc::value::Type::createObject("Bone");
			type.addObjectMember("Index", choc::value::Type::createInt32());
			return type;
		}();

		inline static auto GetBoneValue = [](int32_t index) {
			choc::value::Value value(BoneType);
			value["Index"].set(index);
			return value;
		};

		inline static auto PoseType = [] {
			choc::value::Type type = choc::value::Type::createObject("Pose");
			type.addObjectMember("RootMotion", TransformType);
			type.addObjectMember("AnimationDuration", choc::value::Type::createFloat32());
			type.addObjectMember("AnimationTime", choc::value::Type::createFloat32());
			type.addObjectMember("NumBones", choc::value::Type::createInt32());
			return type;
		}();

		inline static auto GetPoseTypeWithTransforms = [](uint32_t numBones) {
			choc::value::Type type = PoseType;
			type.addObjectMember("BoneTransforms", choc::value::Type::createArray(TransformType, numBones));
			return type;
		};

		inline static auto GetPoseValue = [](uint32_t numBones) {
			++numBones; // +1 for extracted root motion
			choc::value::Value value(GetPoseTypeWithTransforms(numBones));
			Pose* pose = (Pose*)value.getRawData();
			pose->RootMotion = Transform::Identity;
			pose->AnimationDuration = 0.0f;
			pose->AnimationTimePos = 0.0f;
			pose->NumBones = numBones;
			auto* poseBoneTransforms = pose->GetBoneTransforms();
			for (uint32_t i = 0; i < numBones; ++i)
			{
				poseBoneTransforms[i] = Transform::Identity;
			}
			return value;
		};

		explicit NodeProcessor(std::string_view dbgName, UUID id) noexcept
			: dbgName(dbgName), ID(id)
		{
		}

		std::string dbgName;
		UUID ID;

		struct InputEvent
		{
			using TEvent = std::function<void(Identifier)>;

			explicit InputEvent(TEvent ev) noexcept : Event(std::move(ev)) {}

			virtual void operator()(Identifier eventID) noexcept // TODO: event values?
			{
				Event(eventID);
			}

			// Should be bound to NodeProcessor member method
			TEvent Event;
		};

		struct OutputEvent
		{
			void operator()(Identifier eventID) noexcept
			{
				for (auto& out : DestinationEvs)
					(*out)(eventID);
			}

			void AddDestination(const std::shared_ptr<InputEvent>& dest)
			{
				DestinationEvs.push_back(dest);
			}

			// OutputEvent should always have destination Input to call
			std::vector<std::shared_ptr<InputEvent>> DestinationEvs;
			//std::vector<std::function<void(float)>> DestinationEvs;
		};


		InputEvent& AddInEvent(Identifier id, InputEvent::TEvent function = nullptr)
		{
			const auto& [element, inserted] = InEvs.try_emplace(id, function);
			HZ_CORE_ASSERT(inserted);
			return element->second;
		}

		void AddOutEvent(/* Type */ Identifier id, OutputEvent& out)
		{
			const auto& [element, inserted] = OutEvs.insert({ id, out });
			HZ_CORE_ASSERT(inserted);
		}

		choc::value::ValueView& AddInStream(Identifier id, choc::value::ValueView* source = nullptr)
		{
			const auto& [element, inserted] = Ins.try_emplace(id);
			if (source)
				element->second = *source;

			HZ_CORE_ASSERT(inserted);
			return element->second;
		}

		template<typename T>
		choc::value::ValueView& AddOutStream(Identifier id, T& memberVariable)
		{
			if constexpr (std::is_same_v<std::remove_const_t<T>, choc::value::Value> || std::is_same_v<std::remove_const_t<T>, choc::value::ValueView>)
			{
				const auto& [element, inserted] = Outs.try_emplace(id, memberVariable);
				HZ_CORE_ASSERT(inserted);
				return element->second;
			}
			else
			{
				const auto& [element, inserted] = Outs.try_emplace(
					id,
					choc::value::ValueView(choc::value::Type::createPrimitive<T>(), &memberVariable, nullptr)
				);

				HZ_CORE_ASSERT(inserted);
				return element->second;
			}
		}

		virtual void Init(const Skeleton*) {}
		virtual float Process(float timestep) { return 0.0; }

		// duration in seconds
		virtual float GetAnimationDuration() const { return 0.0f; }

		// 0 = beginning of animation, 1 = end of animation
		virtual float GetAnimationTimePos() const { return 0.0f; }
		virtual void SetAnimationTimePos(float timePos) {};

		std::unordered_map<Identifier, InputEvent> InEvs;
		std::unordered_map<Identifier, OutputEvent&> OutEvs;

		std::unordered_map<Identifier, choc::value::ValueView> Ins;
		std::unordered_map<Identifier, choc::value::ValueView> Outs;

		// Note (0x): If the NodeProcessor implementation is changed after graphs have been created,
		//            (e.g. somewhere down the track you decide to add a new input to the node processor)
		//            then it could be the case that the NodeProcessor has an input for which there
		//            is no DefaultValuePlug.
		//            This will then cause graph validation to fail, or worse, crash Hazel with a null ptr deference.
		//            This can be avoided if NodeProcessor inputs are always set to some non-null value.
		std::vector<std::shared_ptr<StreamWriter>> DefaultValuePlugs;


		inline choc::value::ValueView& InValue(Identifier id) { return Ins.at(id); }
		inline const choc::value::ValueView& InValue(Identifier id) const { return Ins.at(id); }
		inline choc::value::ValueView& OutValue(Identifier id) { return Outs.at(id); }
		inline const choc::value::ValueView& OutValue(Identifier id) const { return Outs.at(id); }
		inline InputEvent& InEvent(Identifier id) { return InEvs.at(id); }
		inline OutputEvent& OutEvent(Identifier id) { return OutEvs.at(id); }
	};


	struct StreamWriter : public NodeProcessor
	{
		template<typename T>
		explicit StreamWriter(T&& externalObjectOrDefaultValue, Identifier destinationID, UUID id = UUID()) noexcept
			: NodeProcessor("Stream Writer", id)
			, outV(std::move(externalObjectOrDefaultValue))
			, DestinationID(destinationID)
		{
		}

		inline void operator<<(float value) noexcept
		{
			*(float*)outV.getRawData() = value;
		}

		template<typename T>
		inline void operator<<(T value) noexcept
		{
			*(T*)outV.getRawData() = value;
		}

		// TODO: Stream Writer if used to write from Graph's Input can refer to an external variable.
		//		This would be useful to have a direct connection between the Graph and a wrapper object.
		//		Also passing Graph Input Arrays and other heavy types by copy is not very efficient
		//std::shared_ptr<OutputValue> out;

		Identifier DestinationID;
		choc::value::Value outV;
	};

	template<>
	inline void StreamWriter::operator<<(const choc::value::ValueView& value) noexcept
	{
		outV = value;
	}

	template<>
	inline void StreamWriter::operator<<(const choc::value::ValueView value) noexcept
	{
		outV = value;
	}


} // namespace Hazel::AnimationGraph
