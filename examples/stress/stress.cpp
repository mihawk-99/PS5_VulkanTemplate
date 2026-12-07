/*
 * Vulkan Example - A configurable GPU stress test
 *
 * Grown from indirectdraw.cpp: the plants are drawn by indirect draws whose
 * commands and per-instance data live in GPU buffers, and each plant spins
 * about its own axes as it does in instancing.cpp. Three things turn the load
 * up on top of that: the objects (up to 100000), the number of times the whole
 * scene is recorded into a frame (up to 16), directional shadows (a PCF shadow
 * map, or ray traced shadows against an acceleration structure built the first
 * time ray query is selected), a compute fill over a device-local storage
 * buffer of up to 8 GiB, and churn: a fresh device-local storage buffer every
 * second, allocated while the one from two rounds ago is freed, so the GPU's
 * page tables are rewritten while the scene runs. All of them are set from the
 * sample's own window.
 *
 * Copyright (C) 2016-2025 by Sascha Willems - www.saschawillems.de
 * Copyright (C) 2026 Mihawk
 *
 * This code is licensed under the MIT license (MIT) (http://opensource.org/licenses/MIT)
 */

#include "vulkanexamplebase.h"
#include "VulkanglTFModel.h"

// ps5/src/platform.c's klog helper, one line per call. Declared here rather than
// through platform.h: a header first included inside this sample's namespace
// would land in it (ps5/src/prelude.h says why).
extern "C" void say(const char *format, ...) __attribute__((format(printf, 1, 2)));

class VulkanExample : public VulkanRaytracingSample
{
public:

	// The settings window's ranges
	static constexpr int32_t objectsMin{ 1024 };
	static constexpr int32_t objectsMax{ 100000 };
	static constexpr int32_t objectsDefault{ 12288 };
	static constexpr int32_t drawsMin{ 1 };
	static constexpr int32_t drawsMax{ 16 };
	static constexpr int32_t fillMaxMiB{ 8192 };
	// Churn asks for this much a second, and keeps exactly two buffers alive, so
	// what it holds at rest is twice the slider's value
	static constexpr int32_t churnMaxMiB{ 2048 };
	static constexpr int32_t churnDefault{ 0 };
	static constexpr uint32_t churnSlots{ 2 };
	// A churn buffer is freed churnSlots rounds after the frame that touched it,
	// and a round runs at most once a frame, so the slots must cover the frames
	// still in flight or a free could land under one of them
	static_assert(churnSlots >= maxConcurrentFrames, "churn needs at least as many slots as frames in flight");

	enum ShadowMode {
		shadowOff = 0,
		shadowMap = 1,
		shadowRay = 2
	};

	// The settings window's values
	int32_t objectCount{ objectsDefault };
	int32_t drawsPerFrame{ 1 };
	int32_t shadowMode{ shadowOff };
	int32_t fillMiB{ 0 };
	int32_t churnMiB{ churnDefault };
	bool churnAlways{ false };

	// The scene's object count as the frame that is being built uses it: read
	// from the slider once, in the window's own submission, and then the only
	// value the rebuild, the window's numbers and klog go by
	uint32_t objectsRequested{ static_cast<uint32_t>(objectsDefault) };

	// What the GPU resources were built for
	uint32_t objectsBuilt{ 0 };
	uint32_t fillMiBAllocated{ 0 };
	// What the driver granted for the fill, which is more than was asked for
	VkDeviceSize fillAllocationSize{ 0 };
	bool fillClamped{ false };
	bool fillDirty{ false };

	// Churn: one fresh device-local storage buffer a second, the allocation from
	// two rounds ago freed. Two are alive at any time, so one is always in flight.
	struct ChurnBuffer {
		VkBuffer buffer{ VK_NULL_HANDLE };
		VkDeviceMemory memory{ VK_NULL_HANDLE };
		VkDeviceSize size{ 0 };
		uint32_t mib{ 0 };
	};
	std::array<ChurnBuffer, churnSlots> churnBuffers{};
	uint32_t churnNewest{ 0 };
	uint32_t churnLastFreedMiB{ 0 };
	uint64_t churnRounds{ 0 };
	uint64_t churnFailures{ 0 };
	double churnNextRound{ 0.0 };
	// Set when a round's buffer still has to be touched by a compute dispatch
	int32_t churnTouchSlot{ -1 };

	// What the device reports about its own memory. The console's telemetry has
	// no VRAM counter, so these are the sample's instrument.
	uint32_t deviceLocalHeapCount{ 0 };
	int32_t largestDeviceLocalHeap{ -1 };
	bool memoryBudgetAvailable{ false };

	// Ray query: the device's support, and whether building the acceleration
	// structure has failed (the overlay says so, the combo keeps its entry)
	VkPhysicalDeviceRayQueryFeaturesKHR enabledRayQueryFeatures{};
	bool rayQueryAvailable{ false };
	bool rayQueryFailed{ false };
	std::string rayQueryFailure;

	// One klog line a second
	std::chrono::steady_clock::time_point logStart{};
	uint64_t framesLogged{ 0 };
	uint64_t logFrames{ 0 };

	struct {
		vks::Texture2DArray plants;
		vks::Texture2D ground;
	} textures{};

	struct {
		vkglTF::Model plants;
		vkglTF::Model ground;
		vkglTF::Model skysphere;
	} models{};

	// Per-instance data, as the vertex shader's per-instance attributes read it
	struct InstanceData {
		glm::vec3 pos;
		glm::vec3 rot;
		float scale{ 0.0f };
		uint32_t texIndex{ 0 };
	};
	// The CPU copy is kept: the acceleration structure is rebuilt from it
	std::vector<InstanceData> instanceData;
	vks::Buffer instanceBuffer;
	vks::Buffer indirectCommandsBuffer;
	std::vector<VkDrawIndexedIndirectCommand> indirectCommands;
	uint32_t indirectDrawCount{ 0 };

	struct UniformData {
		glm::mat4 projection;
		glm::mat4 view;
		glm::mat4 lightSpace;
		glm::mat4 depthMVP;
		glm::vec4 lightPos = glm::vec4(0.0f, -50.0f, 25.0f, 1.0f);
		float locSpeed = 0.0f;
		float globSpeed = 0.0f;
	} uniformData;
	std::array<vks::Buffer, maxConcurrentFrames> uniformBuffers;

	VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
	struct {
		VkPipeline plants{ VK_NULL_HANDLE };
		VkPipeline plantsShadowMap{ VK_NULL_HANDLE };
		VkPipeline plantsRayQuery{ VK_NULL_HANDLE };
		VkPipeline ground{ VK_NULL_HANDLE };
		VkPipeline groundShadowMap{ VK_NULL_HANDLE };
		VkPipeline groundRayQuery{ VK_NULL_HANDLE };
		VkPipeline skysphere{ VK_NULL_HANDLE };
		VkPipeline shadow{ VK_NULL_HANDLE };
	} pipelines;

	VkDescriptorSetLayout descriptorSetLayout{ VK_NULL_HANDLE };
	std::array<VkDescriptorSet, maxConcurrentFrames> descriptorSets{};

	// The directional light's depth map
	struct FrameBufferAttachment {
		VkImage image{ VK_NULL_HANDLE };
		VkDeviceMemory mem{ VK_NULL_HANDLE };
		VkImageView view{ VK_NULL_HANDLE };
	};
	struct OffscreenPass {
		int32_t width{ 0 };
		int32_t height{ 0 };
		VkFramebuffer frameBuffer{ VK_NULL_HANDLE };
		FrameBufferAttachment depth{};
		VkRenderPass renderPass{ VK_NULL_HANDLE };
		VkSampler depthSampler{ VK_NULL_HANDLE };
		VkDescriptorImageInfo descriptor{};
	} offscreenPass{};

	// 16 bits of depth is enough for the shadow map, as in shadowmapping
	const VkFormat shadowMapFormat{ VK_FORMAT_D16_UNORM };
	const uint32_t shadowMapSize{ 2048 };

	// Keep the depth range as small as the garden allows
	float zNear{ 10.0f };
	float zFar{ 200.0f };
	float depthBiasConstant{ 1.25f };
	float depthBiasSlope{ 1.75f };
	// Wide enough that the 25-unit garden fits the map while the light circles
	float lightFOV{ 60.0f };

	// Ray traced shadows: one bottom level structure per plant part, and a top
	// level structure over every instance
	struct BlasPart {
		AccelerationStructure accelerationStructure{};
	};
	std::vector<BlasPart> blasParts;
	bool blasBuilt{ false };
	AccelerationStructure topLevelAS{};
	bool tlasBuilt{ false };
	bool tlasStale{ false };
	uint32_t tlasObjects{ 0 };

	// The compute fill: a storage buffer of fillMiB MiB, written every frame
	struct Compute {
		VkDescriptorSetLayout descriptorSetLayout{ VK_NULL_HANDLE };
		VkDescriptorPool descriptorPool{ VK_NULL_HANDLE };
		std::array<VkDescriptorSet, maxConcurrentFrames> descriptorSets{};
		VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
		VkPipeline pipeline{ VK_NULL_HANDLE };
		std::array<vks::Buffer, maxConcurrentFrames> uniformBuffers;
		struct UniformData {
			uint32_t elementCount{ 0 };
			uint32_t frame{ 0 };
			uint32_t pad[2]{};
		} uniformData{};
		// A churn round's buffer has its own set and parameters, so the fill's
		// descriptors are never repointed
		UniformData churnUniformData{};
		std::array<vks::Buffer, churnSlots> churnUniformBuffers;
		std::array<VkDescriptorSet, churnSlots> churnDescriptorSets{};
		struct {
			VkBuffer buffer{ VK_NULL_HANDLE };
			VkDeviceMemory memory{ VK_NULL_HANDLE };
			VkDeviceSize size{ 0 };
			VkDescriptorBufferInfo descriptor{};
		} fill;
		uint32_t frame{ 0 };
	} compute{};

	VulkanExample() : VulkanRaytracingSample()
	{
		title = "Stress test";
		// The base class' render pass keeps the color attachment contents for ray
		// tracing samples; this one clears it every frame like the others
		rayQueryOnly = true;
		enableExtensions();
		enabledDeviceExtensions.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);

		camera.type = Camera::CameraType::firstperson;
		camera.setPerspective(60.0f, (float)width / (float)height, 0.1f, 512.0f);
		camera.setRotation(glm::vec3(-12.0f, 159.0f, 0.0f));
		camera.setTranslation(glm::vec3(0.4f, 1.25f, 0.0f));
		camera.movementSpeed = 5.0f;
		// The light circles the garden slowly
		timerSpeed *= 0.5f;
	}

	~VulkanExample()
	{
		if (device) {
			vkDeviceWaitIdle(device);

			vkDestroyPipeline(device, pipelines.plants, nullptr);
			vkDestroyPipeline(device, pipelines.plantsShadowMap, nullptr);
			vkDestroyPipeline(device, pipelines.plantsRayQuery, nullptr);
			vkDestroyPipeline(device, pipelines.ground, nullptr);
			vkDestroyPipeline(device, pipelines.groundShadowMap, nullptr);
			vkDestroyPipeline(device, pipelines.groundRayQuery, nullptr);
			vkDestroyPipeline(device, pipelines.skysphere, nullptr);
			vkDestroyPipeline(device, pipelines.shadow, nullptr);
			vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
			vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);

			textures.plants.destroy();
			textures.ground.destroy();
			instanceBuffer.destroy();
			indirectCommandsBuffer.destroy();
			for (auto& buffer : uniformBuffers) {
				buffer.destroy();
			}

			if (topLevelAS.handle != VK_NULL_HANDLE) {
				deleteAccelerationStructure(topLevelAS);
			}
			for (auto& part : blasParts) {
				deleteAccelerationStructure(part.accelerationStructure);
			}

			vkDestroySampler(device, offscreenPass.depthSampler, nullptr);
			vkDestroyImageView(device, offscreenPass.depth.view, nullptr);
			vkDestroyImage(device, offscreenPass.depth.image, nullptr);
			vkFreeMemory(device, offscreenPass.depth.mem, nullptr);
			vkDestroyFramebuffer(device, offscreenPass.frameBuffer, nullptr);
			vkDestroyRenderPass(device, offscreenPass.renderPass, nullptr);

			vkDestroyPipeline(device, compute.pipeline, nullptr);
			vkDestroyPipelineLayout(device, compute.pipelineLayout, nullptr);
			vkDestroyDescriptorSetLayout(device, compute.descriptorSetLayout, nullptr);
			vkDestroyDescriptorPool(device, compute.descriptorPool, nullptr);
			for (auto& buffer : compute.uniformBuffers) {
				buffer.destroy();
			}
			for (auto& buffer : compute.churnUniformBuffers) {
				buffer.destroy();
			}
			for (auto& churnBuffer : churnBuffers) {
				destroyStorageBuffer(churnBuffer.buffer, churnBuffer.memory);
				churnBuffer = {};
			}
			freeFillBuffer();
		}
	}

	// Ask the physical device what it can do. Ray query needs three features, and
	// the extension names are only kept if the device has them (getEnabledExtensions).
	virtual void getEnabledFeatures() override
	{
		if (deviceFeatures.samplerAnisotropy) {
			enabledFeatures.samplerAnisotropy = VK_TRUE;
		}
		// VulkanRaytracingSample::enableExtensions asks for these for its storage
		// image; this sample has none, but asking for what is supported is safe
		enabledFeatures.shaderStorageImageWriteWithoutFormat = deviceFeatures.shaderStorageImageWriteWithoutFormat;
		enabledFeatures.shaderStorageImageReadWithoutFormat = deviceFeatures.shaderStorageImageReadWithoutFormat;

		VkPhysicalDeviceBufferDeviceAddressFeaturesKHR bufferDeviceAddressFeatures{};
		bufferDeviceAddressFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR;

		VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures{};
		accelerationStructureFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
		accelerationStructureFeatures.pNext = &bufferDeviceAddressFeatures;

		VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures{};
		rayQueryFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
		rayQueryFeatures.pNext = &accelerationStructureFeatures;

		VkPhysicalDeviceFeatures2 features2{};
		features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
		features2.pNext = &rayQueryFeatures;
		vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

		rayQueryAvailable = rayQueryFeatures.rayQuery && accelerationStructureFeatures.accelerationStructure && bufferDeviceAddressFeatures.bufferDeviceAddress;
		if (rayQueryAvailable) {
			enabledBufferDeviceAddresFeatures = {};
			enabledBufferDeviceAddresFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR;
			enabledBufferDeviceAddresFeatures.bufferDeviceAddress = VK_TRUE;

			enabledAccelerationStructureFeatures = {};
			enabledAccelerationStructureFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
			enabledAccelerationStructureFeatures.accelerationStructure = VK_TRUE;
			enabledAccelerationStructureFeatures.pNext = &enabledBufferDeviceAddresFeatures;

			enabledRayQueryFeatures = {};
			enabledRayQueryFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
			enabledRayQueryFeatures.rayQuery = VK_TRUE;
			enabledRayQueryFeatures.pNext = &enabledAccelerationStructureFeatures;

			deviceCreatepNextChain = &enabledRayQueryFeatures;
		}
	}

	// Called once the physical device's extensions are known: drop what it lacks.
	// A missing ray tracing extension turns ray query off instead of failing the
	// device creation.
	virtual void getEnabledExtensions() override
	{
		static const char* rayExtensions[] = {
			VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
			VK_KHR_RAY_QUERY_EXTENSION_NAME,
			VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME,
			VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
			// VK_KHR_acceleration_structure requires these
			VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME,
			VK_KHR_SPIRV_1_4_EXTENSION_NAME,
			VK_KHR_SHADER_FLOAT_CONTROLS_EXTENSION_NAME,
		};
		auto isRayExtension = [](const char* extension) {
			for (const char* required : rayExtensions) {
				if (strcmp(extension, required) == 0) {
					return true;
				}
			}
			return false;
		};

		bool rayExtensionsComplete = rayQueryAvailable;
		std::vector<const char*> supported;
		for (const char* extension : enabledDeviceExtensions) {
			if (vulkanDevice->extensionSupported(extension)) {
				supported.push_back(extension);
			}
			else if (isRayExtension(extension)) {
				rayExtensionsComplete = false;
			}
		}

		// Ray query needs the whole set: asking for a part of it (ray query
		// without acceleration structures, say) fails the device creation
		if (!rayExtensionsComplete) {
			rayQueryAvailable = false;
			deviceCreatepNextChain = nullptr;
			supported.erase(std::remove_if(supported.begin(), supported.end(), isRayExtension), supported.end());
			say("[Stress] ray query unavailable: the device lacks an acceleration structure extension or feature");
		}
		// The memory budget is reporting only: enabling it costs nothing and gives
		// the sample a VRAM figure to log
		memoryBudgetAvailable = vulkanDevice->extensionSupported(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
		if (memoryBudgetAvailable) {
			supported.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
		}
		enabledDeviceExtensions = supported;
	}

	void loadAssets()
	{
		// The acceleration structure build reads the model's buffers on the device
		if (rayQueryAvailable) {
			vkglTF::memoryPropertyFlags = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
		}
		else {
			// The flag is global to the linked samples: an earlier one may have set it
			vkglTF::memoryPropertyFlags = 0;
		}
		// PS5 fork: assets with a clear licence replace the asset pack's here (ps5/ASSETS.md)
		const uint32_t glTFLoadingFlags = vkglTF::FileLoadingFlags::PreTransformVertices | vkglTF::FileLoadingFlags::PreMultiplyVertexColors | vkglTF::FileLoadingFlags::FlipY;
		models.plants.loadFromFile(getAssetPath() + "models/ps5/plants.gltf", vulkanDevice, queue, glTFLoadingFlags);
		models.ground.loadFromFile(getAssetPath() + "models/ps5/ground_disc.gltf", vulkanDevice, queue, glTFLoadingFlags);
		models.skysphere.loadFromFile(getAssetPath() + "models/ps5/skysphere.gltf", vulkanDevice, queue, glTFLoadingFlags);
		textures.plants.loadFromFile(getAssetPath() + "textures/ps5/texturearray_plants_rgba.ktx", VK_FORMAT_R8G8B8A8_UNORM, vulkanDevice, queue);
		textures.ground.loadFromFile(getAssetPath() + "textures/ps5/ground_dry_rgba.ktx", VK_FORMAT_R8G8B8A8_UNORM, vulkanDevice, queue);

		// The flag is global to the linked samples: leave it as it was found, or a
		// sample that runs after this one asks for buffers its device cannot address
		vkglTF::memoryPropertyFlags = 0;
	}

	// One indirect command per plant part (the plants model has six), and the
	// objects split evenly between them. The commands and the instance data are
	// what a change of objectCount replaces. The count comes in as an argument:
	// it is the frame's one value, never re-read from the slider.
	void buildSceneData(uint32_t count)
	{
		indirectCommands.clear();
		instanceData.clear();

		uint32_t partCount = 0;
		for (auto& node : models.plants.nodes) {
			if (node->mesh) {
				partCount++;
			}
		}
		if (partCount == 0) {
			objectsBuilt = 0;
			indirectDrawCount = 0;
			return;
		}

		objectsBuilt = count;
		instanceData.resize(objectsBuilt);

		std::default_random_engine rndGenerator(benchmark.active ? 0 : (unsigned)time(nullptr));
		std::uniform_real_distribution<float> uniformDist(0.0f, 1.0f);
		const float plantRadius = 25.0f;

		uint32_t firstInstance = 0;
		uint32_t part = 0;
		for (auto& node : models.plants.nodes) {
			if (!node->mesh) {
				continue;
			}
			const auto primitive = node->mesh->primitives[0];

			VkDrawIndexedIndirectCommand command{};
			command.indexCount = primitive->indexCount;
			command.instanceCount = objectsBuilt / partCount + (part < objectsBuilt % partCount ? 1 : 0);
			command.firstIndex = primitive->firstIndex;
			command.vertexOffset = 0;
			command.firstInstance = firstInstance;

			for (uint32_t i = 0; i < command.instanceCount; i++) {
				InstanceData& instance = instanceData[firstInstance + i];
				const float theta = 2.0f * float(M_PI) * uniformDist(rndGenerator);
				const float phi = acos(1.0f - 2.0f * uniformDist(rndGenerator));
				instance.pos = glm::vec3(sin(phi) * cos(theta), 0.0f, cos(phi)) * plantRadius;
				instance.rot = glm::vec3(0.0f, float(M_PI) * uniformDist(rndGenerator), 0.0f);
				instance.scale = 1.0f + uniformDist(rndGenerator) * 2.0f;
				instance.texIndex = part;
			}

			indirectCommands.push_back(command);
			firstInstance += command.instanceCount;
			part++;
		}

		indirectDrawCount = static_cast<uint32_t>(indirectCommands.size());
	}

	void uploadSceneData()
	{
		// Instance data is static until the slider moves: stage it into the device
		// local buffer once, as indirectdraw does
		vks::Buffer stagingBuffer;
		VK_CHECK_RESULT(vulkanDevice->createBuffer(
			VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
			&stagingBuffer,
			instanceData.size() * sizeof(InstanceData),
			instanceData.data()));
		VK_CHECK_RESULT(vulkanDevice->createBuffer(
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			&instanceBuffer,
			stagingBuffer.size));
		vulkanDevice->copyBuffer(&stagingBuffer, &instanceBuffer, queue);
		stagingBuffer.destroy();

		vks::Buffer indirectStaging;
		VK_CHECK_RESULT(vulkanDevice->createBuffer(
			VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
			&indirectStaging,
			indirectCommands.size() * sizeof(VkDrawIndexedIndirectCommand),
			indirectCommands.data()));
		VK_CHECK_RESULT(vulkanDevice->createBuffer(
			VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			&indirectCommandsBuffer,
			indirectStaging.size));
		vulkanDevice->copyBuffer(&indirectStaging, &indirectCommandsBuffer, queue);
		indirectStaging.destroy();
	}

	// The objects slider moved: replace both buffers. The GPU may still be
	// reading the old ones in the other frame in flight, so wait first; a
	// settings change is not a per-frame cost.
	void rebuildSceneBuffers(uint32_t count)
	{
		vkDeviceWaitIdle(device);
		instanceBuffer.destroy();
		indirectCommandsBuffer.destroy();
		buildSceneData(count);
		uploadSceneData();
		// The acceleration structure's instances are the old set now
		if (blasBuilt) {
			tlasStale = true;
		}
		say("[Stress] scene rebuilt: %u objects in %u indirect commands", objectsBuilt, indirectDrawCount);
	}

	void prepareUniformBuffers()
	{
		for (auto& buffer : uniformBuffers) {
			VK_CHECK_RESULT(vulkanDevice->createBuffer(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &buffer, sizeof(UniformData)));
			VK_CHECK_RESULT(buffer.map());
		}
	}

	// The shadow map's render pass: depth only, then readable as a texture
	void prepareOffscreenRenderpass()
	{
		VkAttachmentDescription attachmentDescription{};
		attachmentDescription.format = shadowMapFormat;
		attachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
		attachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachmentDescription.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

		VkAttachmentReference depthReference{};
		depthReference.attachment = 0;
		depthReference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 0;
		subpass.pDepthStencilAttachment = &depthReference;

		std::array<VkSubpassDependency, 2> dependencies{};
		dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
		dependencies[0].dstSubpass = 0;
		dependencies[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		dependencies[0].dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
		dependencies[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
		dependencies[0].dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		dependencies[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		dependencies[1].srcSubpass = 0;
		dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
		dependencies[1].srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
		dependencies[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
		dependencies[1].srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		dependencies[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		dependencies[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

		VkRenderPassCreateInfo renderPassCreateInfo = vks::initializers::renderPassCreateInfo();
		renderPassCreateInfo.attachmentCount = 1;
		renderPassCreateInfo.pAttachments = &attachmentDescription;
		renderPassCreateInfo.subpassCount = 1;
		renderPassCreateInfo.pSubpasses = &subpass;
		renderPassCreateInfo.dependencyCount = static_cast<uint32_t>(dependencies.size());
		renderPassCreateInfo.pDependencies = dependencies.data();
		VK_CHECK_RESULT(vkCreateRenderPass(device, &renderPassCreateInfo, nullptr, &offscreenPass.renderPass));
	}

	void prepareOffscreenFramebuffer()
	{
		offscreenPass.width = shadowMapSize;
		offscreenPass.height = shadowMapSize;

		VkImageCreateInfo image = vks::initializers::imageCreateInfo();
		image.imageType = VK_IMAGE_TYPE_2D;
		image.extent.width = offscreenPass.width;
		image.extent.height = offscreenPass.height;
		image.extent.depth = 1;
		image.mipLevels = 1;
		image.arrayLayers = 1;
		image.samples = VK_SAMPLE_COUNT_1_BIT;
		image.tiling = VK_IMAGE_TILING_OPTIMAL;
		image.format = shadowMapFormat;
		image.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		VK_CHECK_RESULT(vkCreateImage(device, &image, nullptr, &offscreenPass.depth.image));

		VkMemoryAllocateInfo memAlloc = vks::initializers::memoryAllocateInfo();
		VkMemoryRequirements memReqs;
		vkGetImageMemoryRequirements(device, offscreenPass.depth.image, &memReqs);
		memAlloc.allocationSize = memReqs.size;
		memAlloc.memoryTypeIndex = vulkanDevice->getMemoryType(memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		VK_CHECK_RESULT(vkAllocateMemory(device, &memAlloc, nullptr, &offscreenPass.depth.mem));
		VK_CHECK_RESULT(vkBindImageMemory(device, offscreenPass.depth.image, offscreenPass.depth.mem, 0));

		VkImageViewCreateInfo depthStencilView = vks::initializers::imageViewCreateInfo();
		depthStencilView.viewType = VK_IMAGE_VIEW_TYPE_2D;
		depthStencilView.format = shadowMapFormat;
		depthStencilView.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		depthStencilView.subresourceRange.baseMipLevel = 0;
		depthStencilView.subresourceRange.levelCount = 1;
		depthStencilView.subresourceRange.baseArrayLayer = 0;
		depthStencilView.subresourceRange.layerCount = 1;
		depthStencilView.image = offscreenPass.depth.image;
		VK_CHECK_RESULT(vkCreateImageView(device, &depthStencilView, nullptr, &offscreenPass.depth.view));

		VkFilter shadowmapFilter = vks::tools::formatIsFilterable(physicalDevice, shadowMapFormat, VK_IMAGE_TILING_OPTIMAL) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
		VkSamplerCreateInfo sampler = vks::initializers::samplerCreateInfo();
		sampler.magFilter = shadowmapFilter;
		sampler.minFilter = shadowmapFilter;
		sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
		sampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler.addressModeV = sampler.addressModeU;
		sampler.addressModeW = sampler.addressModeU;
		sampler.mipLodBias = 0.0f;
		sampler.maxAnisotropy = 1.0f;
		sampler.minLod = 0.0f;
		sampler.maxLod = 1.0f;
		sampler.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
		VK_CHECK_RESULT(vkCreateSampler(device, &sampler, nullptr, &offscreenPass.depthSampler));

		prepareOffscreenRenderpass();

		VkFramebufferCreateInfo fbufCreateInfo = vks::initializers::framebufferCreateInfo();
		fbufCreateInfo.renderPass = offscreenPass.renderPass;
		fbufCreateInfo.attachmentCount = 1;
		fbufCreateInfo.pAttachments = &offscreenPass.depth.view;
		fbufCreateInfo.width = offscreenPass.width;
		fbufCreateInfo.height = offscreenPass.height;
		fbufCreateInfo.layers = 1;
		VK_CHECK_RESULT(vkCreateFramebuffer(device, &fbufCreateInfo, nullptr, &offscreenPass.frameBuffer));

		offscreenPass.descriptor = vks::initializers::descriptorImageInfo(offscreenPass.depthSampler, offscreenPass.depth.view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
	}

	void setupDescriptors()
	{
		std::vector<VkDescriptorPoolSize> poolSizes = {
			vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, maxConcurrentFrames),
			vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, maxConcurrentFrames * 3),
		};
		if (rayQueryAvailable) {
			poolSizes.push_back(vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, maxConcurrentFrames));
		}
		VkDescriptorPoolCreateInfo descriptorPoolInfo = vks::initializers::descriptorPoolCreateInfo(poolSizes, maxConcurrentFrames);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &descriptorPoolInfo, nullptr, &descriptorPool));

		std::vector<VkDescriptorSetLayoutBinding> setLayoutBindings = {
			// Binding 0 : The frame's matrices and light
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0),
			// Binding 1 : The plants' texture array
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1),
			// Binding 2 : The ground's texture
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2),
			// Binding 3 : The directional light's shadow map
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 3),
		};
		if (rayQueryAvailable) {
			// Binding 4 : The acceleration structure (written when ray query is first used)
			setLayoutBindings.push_back(vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT, 4));
		}
		VkDescriptorSetLayoutCreateInfo descriptorLayout = vks::initializers::descriptorSetLayoutCreateInfo(setLayoutBindings);
		VK_CHECK_RESULT(vkCreateDescriptorSetLayout(device, &descriptorLayout, nullptr, &descriptorSetLayout));

		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(descriptorPool, &descriptorSetLayout, 1);
		for (auto i = 0; i < uniformBuffers.size(); i++) {
			VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &descriptorSets[i]));
			std::vector<VkWriteDescriptorSet> writeDescriptorSets = {
				vks::initializers::writeDescriptorSet(descriptorSets[i], VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0, &uniformBuffers[i].descriptor),
				vks::initializers::writeDescriptorSet(descriptorSets[i], VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, &textures.plants.descriptor),
				vks::initializers::writeDescriptorSet(descriptorSets[i], VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2, &textures.ground.descriptor),
				vks::initializers::writeDescriptorSet(descriptorSets[i], VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3, &offscreenPass.descriptor),
			};
			vkUpdateDescriptorSets(device, static_cast<uint32_t>(writeDescriptorSets.size()), writeDescriptorSets.data(), 0, nullptr);
		}
	}

	// One graphics pipeline: the vertex input, the cull mode, whether it writes
	// depth and whether it is the shadow map's pass decide the rest.
	void createPipeline(VkRenderPass pipelineRenderPass, const char* vertexShader, const char* fragmentShader,
		const VkPipelineVertexInputStateCreateInfo* vertexInput, VkCullModeFlags cullMode,
		bool depthWrite, bool depthBias, VkPipeline* pipeline)
	{
		VkPipelineInputAssemblyStateCreateInfo inputAssemblyState = vks::initializers::pipelineInputAssemblyStateCreateInfo(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 0, VK_FALSE);
		VkPipelineRasterizationStateCreateInfo rasterizationState = vks::initializers::pipelineRasterizationStateCreateInfo(VK_POLYGON_MODE_FILL, cullMode, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0);
		rasterizationState.depthBiasEnable = depthBias ? VK_TRUE : VK_FALSE;
		VkPipelineColorBlendAttachmentState blendAttachmentState = vks::initializers::pipelineColorBlendAttachmentState(0xf, VK_FALSE);
		VkPipelineColorBlendStateCreateInfo colorBlendState = vks::initializers::pipelineColorBlendStateCreateInfo(depthBias ? 0 : 1, &blendAttachmentState);
		VkPipelineDepthStencilStateCreateInfo depthStencilState = vks::initializers::pipelineDepthStencilStateCreateInfo(VK_TRUE, depthWrite, VK_COMPARE_OP_LESS_OR_EQUAL);
		VkPipelineViewportStateCreateInfo viewportState = vks::initializers::pipelineViewportStateCreateInfo(1, 1, 0);
		VkPipelineMultisampleStateCreateInfo multisampleState = vks::initializers::pipelineMultisampleStateCreateInfo(VK_SAMPLE_COUNT_1_BIT, 0);
		std::vector<VkDynamicState> dynamicStateEnables = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		if (depthBias) {
			dynamicStateEnables.push_back(VK_DYNAMIC_STATE_DEPTH_BIAS);
		}
		VkPipelineDynamicStateCreateInfo dynamicState = vks::initializers::pipelineDynamicStateCreateInfo(dynamicStateEnables);

		std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages{};
		shaderStages[0] = loadShader(getShadersPath() + vertexShader, VK_SHADER_STAGE_VERTEX_BIT);
		shaderStages[1] = loadShader(getShadersPath() + fragmentShader, VK_SHADER_STAGE_FRAGMENT_BIT);

		VkGraphicsPipelineCreateInfo pipelineCreateInfo = vks::initializers::pipelineCreateInfo(pipelineLayout, pipelineRenderPass);
		pipelineCreateInfo.pInputAssemblyState = &inputAssemblyState;
		pipelineCreateInfo.pRasterizationState = &rasterizationState;
		pipelineCreateInfo.pColorBlendState = &colorBlendState;
		pipelineCreateInfo.pMultisampleState = &multisampleState;
		pipelineCreateInfo.pViewportState = &viewportState;
		pipelineCreateInfo.pDepthStencilState = &depthStencilState;
		pipelineCreateInfo.pDynamicState = &dynamicState;
		pipelineCreateInfo.pVertexInputState = vertexInput;
		pipelineCreateInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
		pipelineCreateInfo.pStages = shaderStages.data();
		VK_CHECK_RESULT(vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCreateInfo, nullptr, pipeline));
	}

	void preparePipelines()
	{
		VkPipelineLayoutCreateInfo pipelineLayoutCI = vks::initializers::pipelineLayoutCreateInfo(&descriptorSetLayout, 1);
		VK_CHECK_RESULT(vkCreatePipelineLayout(device, &pipelineLayoutCI, nullptr, &pipelineLayout));

		// The plants: mesh vertices at binding 0, per-instance data at binding 1
		std::vector<VkVertexInputBindingDescription> instancedBindings = {
			vks::initializers::vertexInputBindingDescription(0, sizeof(vkglTF::Vertex), VK_VERTEX_INPUT_RATE_VERTEX),
			vks::initializers::vertexInputBindingDescription(1, sizeof(InstanceData), VK_VERTEX_INPUT_RATE_INSTANCE),
		};
		std::vector<VkVertexInputAttributeDescription> instancedAttributes = {
			vks::initializers::vertexInputAttributeDescription(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0),
			vks::initializers::vertexInputAttributeDescription(0, 1, VK_FORMAT_R32G32B32_SFLOAT, sizeof(float) * 3),
			vks::initializers::vertexInputAttributeDescription(0, 2, VK_FORMAT_R32G32_SFLOAT, sizeof(float) * 6),
			vks::initializers::vertexInputAttributeDescription(0, 3, VK_FORMAT_R32G32B32_SFLOAT, sizeof(float) * 8),
			vks::initializers::vertexInputAttributeDescription(1, 4, VK_FORMAT_R32G32B32_SFLOAT, offsetof(InstanceData, pos)),
			vks::initializers::vertexInputAttributeDescription(1, 5, VK_FORMAT_R32G32B32_SFLOAT, offsetof(InstanceData, rot)),
			vks::initializers::vertexInputAttributeDescription(1, 6, VK_FORMAT_R32_SFLOAT, offsetof(InstanceData, scale)),
			vks::initializers::vertexInputAttributeDescription(1, 7, VK_FORMAT_R32_SINT, offsetof(InstanceData, texIndex)),
		};
		VkPipelineVertexInputStateCreateInfo instancedInput = vks::initializers::pipelineVertexInputStateCreateInfo();
		instancedInput.pVertexBindingDescriptions = instancedBindings.data();
		instancedInput.vertexBindingDescriptionCount = static_cast<uint32_t>(instancedBindings.size());
		instancedInput.pVertexAttributeDescriptions = instancedAttributes.data();
		instancedInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(instancedAttributes.size());

		// The ground, the sky and the shadow map are not instanced: binding 0 only
		std::vector<VkVertexInputBindingDescription> plainBindings = {
			vks::initializers::vertexInputBindingDescription(0, sizeof(vkglTF::Vertex), VK_VERTEX_INPUT_RATE_VERTEX),
		};
		std::vector<VkVertexInputAttributeDescription> plainAttributes = {
			vks::initializers::vertexInputAttributeDescription(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0),
			vks::initializers::vertexInputAttributeDescription(0, 1, VK_FORMAT_R32G32B32_SFLOAT, sizeof(float) * 3),
			vks::initializers::vertexInputAttributeDescription(0, 2, VK_FORMAT_R32G32_SFLOAT, sizeof(float) * 6),
			vks::initializers::vertexInputAttributeDescription(0, 3, VK_FORMAT_R32G32B32_SFLOAT, sizeof(float) * 8),
		};
		VkPipelineVertexInputStateCreateInfo plainInput = vks::initializers::pipelineVertexInputStateCreateInfo();
		plainInput.pVertexBindingDescriptions = plainBindings.data();
		plainInput.vertexBindingDescriptionCount = static_cast<uint32_t>(plainBindings.size());
		plainInput.pVertexAttributeDescriptions = plainAttributes.data();
		plainInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(plainAttributes.size());

		// Scene variants, one per shadow mode
		createPipeline(renderPass, "stress/plants.vert.spv", "stress/plants.frag.spv", &instancedInput, VK_CULL_MODE_NONE, true, false, &pipelines.plants);
		createPipeline(renderPass, "stress/plants.vert.spv", "stress/plants_shadowmap.frag.spv", &instancedInput, VK_CULL_MODE_NONE, true, false, &pipelines.plantsShadowMap);
		createPipeline(renderPass, "stress/ground.vert.spv", "stress/ground.frag.spv", &plainInput, VK_CULL_MODE_BACK_BIT, true, false, &pipelines.ground);
		createPipeline(renderPass, "stress/ground.vert.spv", "stress/ground_shadowmap.frag.spv", &plainInput, VK_CULL_MODE_BACK_BIT, true, false, &pipelines.groundShadowMap);
		createPipeline(renderPass, "stress/skysphere.vert.spv", "stress/skysphere.frag.spv", &plainInput, VK_CULL_MODE_FRONT_BIT, false, false, &pipelines.skysphere);

		// The shadow map pass (depth only, depth biased, both faces cast)
		createPipeline(offscreenPass.renderPass, "stress/shadow.vert.spv", "stress/shadow.frag.spv", &instancedInput, VK_CULL_MODE_NONE, true, true, &pipelines.shadow);

		// Ray traced shadows, when the device can do them
		if (rayQueryAvailable) {
			createPipeline(renderPass, "stress/plants.vert.spv", "stress/plants_rayquery.frag.spv", &instancedInput, VK_CULL_MODE_NONE, true, false, &pipelines.plantsRayQuery);
			createPipeline(renderPass, "stress/ground.vert.spv", "stress/ground_rayquery.frag.spv", &plainInput, VK_CULL_MODE_BACK_BIT, true, false, &pipelines.groundRayQuery);
		}
	}

	// One buffer whose memory is allocated with the device address flag, as
	// acceleration structure storage and build input need
	bool createDeviceAddressBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memoryProperties,
		VkBuffer& buffer, VkDeviceMemory& memory, const void* data = nullptr)
	{
		VkBufferCreateInfo bufferCreateInfo = vks::initializers::bufferCreateInfo(usage, size);
		if (vkCreateBuffer(device, &bufferCreateInfo, nullptr, &buffer) != VK_SUCCESS) {
			buffer = VK_NULL_HANDLE;
			return false;
		}

		VkMemoryRequirements memoryRequirements{};
		vkGetBufferMemoryRequirements(device, buffer, &memoryRequirements);
		VkMemoryAllocateFlagsInfo memoryAllocateFlagsInfo{};
		memoryAllocateFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
		memoryAllocateFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT_KHR;
		VkMemoryAllocateInfo memoryAllocateInfo = vks::initializers::memoryAllocateInfo();
		memoryAllocateInfo.pNext = &memoryAllocateFlagsInfo;
		memoryAllocateInfo.allocationSize = memoryRequirements.size;
		memoryAllocateInfo.memoryTypeIndex = vulkanDevice->getMemoryType(memoryRequirements.memoryTypeBits, memoryProperties);
		if (vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &memory) != VK_SUCCESS) {
			vkDestroyBuffer(device, buffer, nullptr);
			buffer = VK_NULL_HANDLE;
			memory = VK_NULL_HANDLE;
			return false;
		}
		if (vkBindBufferMemory(device, buffer, memory, 0) != VK_SUCCESS) {
			vkFreeMemory(device, memory, nullptr);
			vkDestroyBuffer(device, buffer, nullptr);
			buffer = VK_NULL_HANDLE;
			memory = VK_NULL_HANDLE;
			return false;
		}

		if (data) {
			void* mapped = nullptr;
			if (vkMapMemory(device, memory, 0, size, 0, &mapped) != VK_SUCCESS) {
				return false;
			}
			memcpy(mapped, data, size);
			vkUnmapMemory(device, memory);
		}
		return true;
	}

	bool createScratchBuffer(VkDeviceSize size, ScratchBuffer& scratchBuffer)
	{
		if (!createDeviceAddressBuffer(size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, scratchBuffer.handle, scratchBuffer.memory)) {
			return false;
		}
		VkBufferDeviceAddressInfoKHR bufferDeviceAddressInfo{};
		bufferDeviceAddressInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
		bufferDeviceAddressInfo.buffer = scratchBuffer.handle;
		scratchBuffer.deviceAddress = vkGetBufferDeviceAddressKHR(device, &bufferDeviceAddressInfo);
		return true;
	}

	bool createAccelerationStructureObject(AccelerationStructure& accelerationStructure, VkAccelerationStructureTypeKHR type,
		const VkAccelerationStructureBuildSizesInfoKHR& buildSizes)
	{
		if (!createDeviceAddressBuffer(buildSizes.accelerationStructureSize,
			VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, accelerationStructure.buffer, accelerationStructure.memory)) {
			return false;
		}
		VkAccelerationStructureCreateInfoKHR accelerationStructureCreateInfo{};
		accelerationStructureCreateInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
		accelerationStructureCreateInfo.buffer = accelerationStructure.buffer;
		accelerationStructureCreateInfo.size = buildSizes.accelerationStructureSize;
		accelerationStructureCreateInfo.type = type;
		if (vkCreateAccelerationStructureKHR(device, &accelerationStructureCreateInfo, nullptr, &accelerationStructure.handle) != VK_SUCCESS) {
			accelerationStructure.handle = VK_NULL_HANDLE;
			vkFreeMemory(device, accelerationStructure.memory, nullptr);
			vkDestroyBuffer(device, accelerationStructure.buffer, nullptr);
			accelerationStructure.memory = VK_NULL_HANDLE;
			accelerationStructure.buffer = VK_NULL_HANDLE;
			return false;
		}
		VkAccelerationStructureDeviceAddressInfoKHR accelerationDeviceAddressInfo{};
		accelerationDeviceAddressInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
		accelerationDeviceAddressInfo.accelerationStructure = accelerationStructure.handle;
		accelerationStructure.deviceAddress = vkGetAccelerationStructureDeviceAddressKHR(device, &accelerationDeviceAddressInfo);
		return true;
	}

	void buildAccelerationStructure(VkAccelerationStructureBuildGeometryInfoKHR& buildInfo,
		const VkAccelerationStructureBuildRangeInfoKHR& rangeInfo, ScratchBuffer& scratchBuffer)
	{
		VkAccelerationStructureBuildRangeInfoKHR* range = const_cast<VkAccelerationStructureBuildRangeInfoKHR*>(&rangeInfo);
		VkCommandBuffer commandBuffer = vulkanDevice->createCommandBuffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY, true);
		vkCmdBuildAccelerationStructuresKHR(commandBuffer, 1, &buildInfo, &range);
		vulkanDevice->flushCommandBuffer(commandBuffer, queue);
		deleteScratchBuffer(scratchBuffer);
		scratchBuffer = {};
	}

	// One bottom level structure over the plants model's triangles, per plant
	// part: the six parts share the model's vertex and index buffers, and differ
	// in their first index.
	bool buildBottomLevelAccelerationStructures()
	{
		if (blasBuilt) {
			return true;
		}

		const uint64_t vertexAddress = getBufferDeviceAddress(models.plants.vertices.buffer);
		const uint64_t indexAddress = getBufferDeviceAddress(models.plants.indices.buffer);

		blasParts.clear();
		for (auto& node : models.plants.nodes) {
			if (!node->mesh) {
				continue;
			}
			const auto primitive = node->mesh->primitives[0];
			const uint32_t primitiveCount = primitive->indexCount / 3;
			if (primitiveCount == 0) {
				continue;
			}

			VkAccelerationStructureGeometryKHR geometry = vks::initializers::accelerationStructureGeometryKHR();
			geometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
			geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
			geometry.geometry.triangles.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
			geometry.geometry.triangles.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
			geometry.geometry.triangles.vertexData.deviceAddress = vertexAddress;
			geometry.geometry.triangles.vertexStride = sizeof(vkglTF::Vertex);
			geometry.geometry.triangles.maxVertex = models.plants.vertices.count - 1;
			geometry.geometry.triangles.indexType = VK_INDEX_TYPE_UINT32;
			geometry.geometry.triangles.indexData.deviceAddress = indexAddress + primitive->firstIndex * sizeof(uint32_t);

			VkAccelerationStructureBuildGeometryInfoKHR buildInfo = vks::initializers::accelerationStructureBuildGeometryInfoKHR();
			buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
			buildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
			buildInfo.geometryCount = 1;
			buildInfo.pGeometries = &geometry;

			VkAccelerationStructureBuildSizesInfoKHR buildSizes = vks::initializers::accelerationStructureBuildSizesInfoKHR();
			vkGetAccelerationStructureBuildSizesKHR(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &buildSizes);

			BlasPart part{};
			if (!createAccelerationStructureObject(part.accelerationStructure, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, buildSizes)) {
				return false;
			}

			ScratchBuffer scratchBuffer{};
			if (!createScratchBuffer(buildSizes.buildScratchSize, scratchBuffer)) {
				deleteAccelerationStructure(part.accelerationStructure);
				return false;
			}

			VkAccelerationStructureBuildGeometryInfoKHR buildGeometryInfo = vks::initializers::accelerationStructureBuildGeometryInfoKHR();
			buildGeometryInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
			buildGeometryInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
			buildGeometryInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
			buildGeometryInfo.dstAccelerationStructure = part.accelerationStructure.handle;
			buildGeometryInfo.geometryCount = 1;
			buildGeometryInfo.pGeometries = &geometry;
			buildGeometryInfo.scratchData.deviceAddress = scratchBuffer.deviceAddress;

			VkAccelerationStructureBuildRangeInfoKHR rangeInfo{};
			rangeInfo.primitiveCount = primitiveCount;
			buildAccelerationStructure(buildGeometryInfo, rangeInfo, scratchBuffer);

			blasParts.push_back(part);
		}

		blasBuilt = !blasParts.empty();
		return blasBuilt;
	}

	// The top level structure: every instance, with the transform the vertex
	// shader gives it. The shader keeps spinning the plants afterwards, so the
	// structure is rebuilt when ray query is selected again or the objects change.
	bool buildTopLevelAccelerationStructure()
	{
		if (objectsBuilt == 0 || blasParts.empty()) {
			return false;
		}

		std::vector<VkAccelerationStructureInstanceKHR> instances(objectsBuilt);
		uint32_t partIndex = 0;
		for (const auto& command : indirectCommands) {
			if (partIndex >= blasParts.size()) {
				break;
			}
			for (uint32_t i = 0; i < command.instanceCount; i++) {
				const InstanceData& instance = instanceData[command.firstInstance + i];
				VkAccelerationStructureInstanceKHR& accelerationInstance = instances[command.firstInstance + i];

				const glm::vec3 rotation = instance.rot + glm::vec3(uniformData.locSpeed, uniformData.globSpeed, uniformData.locSpeed);
				glm::mat4 rotationMatrix(1.0f);
				rotationMatrix = glm::rotate(rotationMatrix, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
				rotationMatrix = glm::rotate(rotationMatrix, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
				rotationMatrix = glm::rotate(rotationMatrix, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));

				for (int row = 0; row < 3; row++) {
					for (int column = 0; column < 3; column++) {
						accelerationInstance.transform.matrix[row][column] = instance.scale * rotationMatrix[column][row];
					}
					accelerationInstance.transform.matrix[row][3] = instance.pos[row];
				}
				accelerationInstance.instanceCustomIndex = 0;
				accelerationInstance.mask = 0xFF;
				accelerationInstance.instanceShaderBindingTableRecordOffset = 0;
				accelerationInstance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
				accelerationInstance.accelerationStructureReference = blasParts[partIndex].accelerationStructure.deviceAddress;
			}
			partIndex++;
		}

		VkBuffer instancesBuffer = VK_NULL_HANDLE;
		VkDeviceMemory instancesMemory = VK_NULL_HANDLE;
		if (!createDeviceAddressBuffer(instances.size() * sizeof(VkAccelerationStructureInstanceKHR),
			VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
			instancesBuffer, instancesMemory, instances.data())) {
			return false;
		}

		VkBufferDeviceAddressInfoKHR instancesAddressInfo{};
		instancesAddressInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
		instancesAddressInfo.buffer = instancesBuffer;

		VkAccelerationStructureGeometryKHR geometry = vks::initializers::accelerationStructureGeometryKHR();
		geometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
		geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
		geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
		geometry.geometry.instances.arrayOfPointers = VK_FALSE;
		geometry.geometry.instances.data.deviceAddress = vkGetBufferDeviceAddressKHR(device, &instancesAddressInfo);

		VkAccelerationStructureBuildGeometryInfoKHR buildInfo = vks::initializers::accelerationStructureBuildGeometryInfoKHR();
		buildInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		buildInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		buildInfo.geometryCount = 1;
		buildInfo.pGeometries = &geometry;

		const uint32_t primitiveCount = static_cast<uint32_t>(instances.size());
		VkAccelerationStructureBuildSizesInfoKHR buildSizes = vks::initializers::accelerationStructureBuildSizesInfoKHR();
		vkGetAccelerationStructureBuildSizesKHR(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &buildInfo, &primitiveCount, &buildSizes);

		if (!createAccelerationStructureObject(topLevelAS, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, buildSizes)) {
			vkDestroyBuffer(device, instancesBuffer, nullptr);
			vkFreeMemory(device, instancesMemory, nullptr);
			return false;
		}

		ScratchBuffer scratchBuffer{};
		if (!createScratchBuffer(buildSizes.buildScratchSize, scratchBuffer)) {
			vkDestroyBuffer(device, instancesBuffer, nullptr);
			vkFreeMemory(device, instancesMemory, nullptr);
			deleteAccelerationStructure(topLevelAS);
			topLevelAS = {};
			return false;
		}

		VkAccelerationStructureBuildGeometryInfoKHR buildGeometryInfo = vks::initializers::accelerationStructureBuildGeometryInfoKHR();
		buildGeometryInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		buildGeometryInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		buildGeometryInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		buildGeometryInfo.dstAccelerationStructure = topLevelAS.handle;
		buildGeometryInfo.geometryCount = 1;
		buildGeometryInfo.pGeometries = &geometry;
		buildGeometryInfo.scratchData.deviceAddress = scratchBuffer.deviceAddress;

		VkAccelerationStructureBuildRangeInfoKHR rangeInfo{};
		rangeInfo.primitiveCount = primitiveCount;
		buildAccelerationStructure(buildGeometryInfo, rangeInfo, scratchBuffer);

		// The build read the instance buffer; the structure owns its copy now
		vkDestroyBuffer(device, instancesBuffer, nullptr);
		vkFreeMemory(device, instancesMemory, nullptr);

		tlasObjects = objectsBuilt;
		tlasBuilt = true;
		writeAccelerationStructureDescriptors();
		return true;
	}

	void writeAccelerationStructureDescriptors()
	{
		VkWriteDescriptorSetAccelerationStructureKHR accelerationStructureInfo{};
		accelerationStructureInfo.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
		accelerationStructureInfo.accelerationStructureCount = 1;
		accelerationStructureInfo.pAccelerationStructures = &topLevelAS.handle;

		for (auto& descriptorSet : descriptorSets) {
			VkWriteDescriptorSet write{};
			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.pNext = &accelerationStructureInfo;
			write.dstSet = descriptorSet;
			write.dstBinding = 4;
			write.descriptorCount = 1;
			write.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		}
	}

	// Build the acceleration structure the first time ray query is selected (and
	// again when the objects change or ray query is selected anew). A failure is
	// reported in the window, never fatal.
	void ensureRayTracingScene()
	{
		if (!rayQueryAvailable || rayQueryFailed || shadowMode != shadowRay) {
			return;
		}
		if (tlasBuilt && !tlasStale && tlasObjects == objectsBuilt) {
			return;
		}

		vkDeviceWaitIdle(device);
		if (tlasBuilt) {
			deleteAccelerationStructure(topLevelAS);
			topLevelAS = {};
			tlasBuilt = false;
		}
		tlasStale = false;

		bool ok = false;
		try {
			ok = buildBottomLevelAccelerationStructures() && buildTopLevelAccelerationStructure();
		}
		catch (const std::exception& exception) {
			rayQueryFailure = exception.what();
		}
		if (ok) {
			rayQueryFailed = false;
			say("[Stress] ray query: acceleration structure built for %u objects", objectsBuilt);
		}
		else {
			rayQueryFailed = true;
			if (rayQueryFailure.empty()) {
				rayQueryFailure = "the acceleration structure could not be built";
			}
			say("[Stress] ray query failed: %s", rayQueryFailure.c_str());
		}
	}

	// One device-local storage buffer of exactly the size asked for: the fill and
	// every churn round are the same kind of allocation, and every failure is
	// returned rather than thrown, so a request the heap cannot serve is a number
	// in the window, not a dead title
	bool createStorageBuffer(VkDeviceSize size, VkBuffer& buffer, VkDeviceMemory& memory, VkDeviceSize& allocated)
	{
		VkBufferCreateInfo bufferInfo = vks::initializers::bufferCreateInfo(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, size);
		if (vkCreateBuffer(device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
			buffer = VK_NULL_HANDLE;
			return false;
		}

		VkMemoryRequirements memReqs{};
		vkGetBufferMemoryRequirements(device, buffer, &memReqs);
		// A device with no device-local type for this buffer is a failure to
		// report, not an exception (getMemoryType throws without a found flag)
		VkBool32 typeFound = VK_FALSE;
		const uint32_t memoryTypeIndex = vulkanDevice->getMemoryType(memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &typeFound);
		if (!typeFound) {
			vkDestroyBuffer(device, buffer, nullptr);
			buffer = VK_NULL_HANDLE;
			return false;
		}
		VkMemoryAllocateInfo memAlloc = vks::initializers::memoryAllocateInfo();
		memAlloc.allocationSize = memReqs.size;
		memAlloc.memoryTypeIndex = memoryTypeIndex;
		if (vkAllocateMemory(device, &memAlloc, nullptr, &memory) != VK_SUCCESS) {
			vkDestroyBuffer(device, buffer, nullptr);
			buffer = VK_NULL_HANDLE;
			memory = VK_NULL_HANDLE;
			return false;
		}
		if (vkBindBufferMemory(device, buffer, memory, 0) != VK_SUCCESS) {
			vkDestroyBuffer(device, buffer, nullptr);
			vkFreeMemory(device, memory, nullptr);
			buffer = VK_NULL_HANDLE;
			memory = VK_NULL_HANDLE;
			return false;
		}
		allocated = memReqs.size;
		return true;
	}

	void destroyStorageBuffer(VkBuffer& buffer, VkDeviceMemory& memory)
	{
		if (buffer != VK_NULL_HANDLE) {
			vkDestroyBuffer(device, buffer, nullptr);
			buffer = VK_NULL_HANDLE;
		}
		if (memory != VK_NULL_HANDLE) {
			vkFreeMemory(device, memory, nullptr);
			memory = VK_NULL_HANDLE;
		}
	}

	bool createFillBuffer(VkDeviceSize size)
	{
		if (!createStorageBuffer(size, compute.fill.buffer, compute.fill.memory, fillAllocationSize)) {
			return false;
		}
		compute.fill.size = size;
		compute.fill.descriptor.buffer = compute.fill.buffer;
		compute.fill.descriptor.offset = 0;
		compute.fill.descriptor.range = size;
		return true;
	}

	void freeFillBuffer()
	{
		destroyStorageBuffer(compute.fill.buffer, compute.fill.memory);
		fillAllocationSize = 0;
		compute.fill.size = 0;
		compute.fill.descriptor = VkDescriptorBufferInfo{};
	}

	void updateFillDescriptors()
	{
		for (auto& descriptorSet : compute.descriptorSets) {
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(descriptorSet, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0, &compute.fill.descriptor);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		}
	}

	// The fill slider moved: free the old buffer and take the largest size the
	// heap grants - halving a request that is far too big, then stepping down in
	// 64 MiB steps to find the ceiling. A failure is reported, never fatal.
	void rebuildFillBuffer()
	{
		fillDirty = false;
		vkDeviceWaitIdle(device);
		freeFillBuffer();
		fillMiBAllocated = 0;
		fillClamped = false;
		if (fillMiB <= 0) {
			say("[Stress] compute fill: off");
			return;
		}
		const uint32_t requested = static_cast<uint32_t>(fillMiB);
		uint32_t size = requested;
		while (true) {
			if (createFillBuffer(static_cast<VkDeviceSize>(size) * 1024 * 1024)) {
				fillMiBAllocated = size;
				fillClamped = size != requested;
				updateFillDescriptors();
				say("[Stress] compute fill: requested %u MiB, allocated %u MiB", requested, fillMiBAllocated);
				return;
			}
			if (size == 1) {
				break;
			}
			if (size > 512) {
				size /= 2;
			}
			else if (size > 64) {
				size = std::max<uint32_t>(64, size - 64);
			}
			else {
				size = 1;
			}
		}
		fillClamped = true;
		say("[Stress] compute fill: %u MiB requested, allocation failed, fill off", requested);
	}

	// One churn round: a fresh device-local storage buffer of Churn MiB/s, and the
	// allocation two rounds old goes away. Two stay alive, so one is always in
	// flight while the GPU's page tables are rewritten. A failed allocation frees
	// nothing, keeps both sizes and only counts: the round is skipped.
	void churnRound()
	{
		churnRounds++;
		const uint32_t mib = static_cast<uint32_t>(churnMiB);
		// The slot of the oldest allocation: it is freed once the new one exists
		const uint32_t slot = (churnNewest + 1) % churnSlots;

		VkBuffer buffer{ VK_NULL_HANDLE };
		VkDeviceMemory memory{ VK_NULL_HANDLE };
		VkDeviceSize allocated{ 0 };
		if (!createStorageBuffer(static_cast<VkDeviceSize>(mib) * 1024 * 1024, buffer, memory, allocated)) {
			churnFailures++;
			say("[Stress] churn: %u MiB could not be allocated, round=%llu failures=%llu, the %u live buffers are kept",
				mib,
				static_cast<unsigned long long>(churnRounds),
				static_cast<unsigned long long>(churnFailures),
				churnSlots);
			return;
		}

		churnLastFreedMiB = churnBuffers[slot].mib;
		destroyStorageBuffer(churnBuffers[slot].buffer, churnBuffers[slot].memory);
		churnBuffers[slot] = { buffer, memory, allocated, mib };
		churnNewest = slot;

		if (churnAlways) {
			// This frame's command buffer touches it, with a set of its own so the
			// fill's descriptors are never repointed
			compute.churnUniformData.elementCount = static_cast<uint32_t>(allocated / sizeof(glm::uvec4));
			compute.churnUniformData.frame = static_cast<uint32_t>(churnRounds);
			memcpy(compute.churnUniformBuffers[slot].mapped, &compute.churnUniformData, sizeof(compute.churnUniformData));
			VkDescriptorBufferInfo descriptor{};
			descriptor.buffer = buffer;
			descriptor.offset = 0;
			descriptor.range = allocated;
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(compute.churnDescriptorSets[slot], VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0, &descriptor);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
			churnTouchSlot = static_cast<int32_t>(slot);
		}

		say("[Stress] churn alloc=%u freed=%u round=%llu failures=%llu",
			mib,
			churnLastFreedMiB,
			static_cast<unsigned long long>(churnRounds),
			static_cast<unsigned long long>(churnFailures));
	}

	// Churn off: its memory goes back, so the fill and a later round can use it.
	// The last round's touch may be one frame old and still in flight, so the
	// device is waited on once here rather than per round.
	void freeChurnBuffers()
	{
		if (churnBuffers[0].buffer == VK_NULL_HANDLE && churnBuffers[1].buffer == VK_NULL_HANDLE) {
			return;
		}
		vkDeviceWaitIdle(device);
		uint64_t freed = 0;
		for (auto& churnBuffer : churnBuffers) {
			freed += churnBuffer.mib;
			destroyStorageBuffer(churnBuffer.buffer, churnBuffer.memory);
			churnBuffer = {};
		}
		churnNewest = 0;
		churnTouchSlot = -1;
		say("[Stress] churn: off, %llu MiB returned", static_cast<unsigned long long>(freed));
	}

	// Once a second while the slider asks for it: one round. A paused sample has
	// no load to rewrite page tables under, so it churns only when told to.
	void updateChurn()
	{
		if (churnMiB <= 0) {
			churnNextRound = 0.0;
			freeChurnBuffers();
			return;
		}
		const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
		if (churnNextRound == 0.0) {
			// The slider was just turned up: the first round is a second away
			churnNextRound = now + 1.0;
			return;
		}
		if (now < churnNextRound) {
			return;
		}
		// One round a frame at most, even when a frame took longer than a second
		churnNextRound = now + 1.0;
		if (paused && !churnAlways) {
			return;
		}
		churnRound();
	}

	void prepareCompute()
	{
		// The dispatch goes in the frame's own command buffer: the console serves
		// every queue family from the graphics ring, so no separate queue is needed
		const uint32_t descriptorSetCount = maxConcurrentFrames + churnSlots;
		std::vector<VkDescriptorPoolSize> poolSizes = {
			vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, descriptorSetCount),
			vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, descriptorSetCount),
		};
		VkDescriptorPoolCreateInfo descriptorPoolInfo = vks::initializers::descriptorPoolCreateInfo(poolSizes, descriptorSetCount);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &descriptorPoolInfo, nullptr, &compute.descriptorPool));

		// Binding 0 : The fill buffer
		// Binding 1 : This frame's element count and frame number
		std::vector<VkDescriptorSetLayoutBinding> setLayoutBindings = {
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 0),
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 1),
		};
		VkDescriptorSetLayoutCreateInfo descriptorLayout = vks::initializers::descriptorSetLayoutCreateInfo(setLayoutBindings);
		VK_CHECK_RESULT(vkCreateDescriptorSetLayout(device, &descriptorLayout, nullptr, &compute.descriptorSetLayout));

		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(compute.descriptorPool, &compute.descriptorSetLayout, 1);

		for (auto& buffer : compute.uniformBuffers) {
			VK_CHECK_RESULT(vulkanDevice->createBuffer(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &buffer, sizeof(compute.uniformData)));
			VK_CHECK_RESULT(buffer.map());
		}

		for (auto i = 0; i < compute.descriptorSets.size(); i++) {
			VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &compute.descriptorSets[i]));
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(compute.descriptorSets[i], VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, &compute.uniformBuffers[i].descriptor);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		}

		// A churn buffer is touched with the same pipeline, so each slot has its
		// own set and its own parameters; binding 0 is written when the round's
		// buffer exists
		for (uint32_t slot = 0; slot < churnSlots; slot++) {
			VK_CHECK_RESULT(vulkanDevice->createBuffer(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &compute.churnUniformBuffers[slot], sizeof(compute.churnUniformData)));
			VK_CHECK_RESULT(compute.churnUniformBuffers[slot].map());
			VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &compute.churnDescriptorSets[slot]));
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(compute.churnDescriptorSets[slot], VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, &compute.churnUniformBuffers[slot].descriptor);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		}

		VkPipelineLayoutCreateInfo pipelineLayoutCI = vks::initializers::pipelineLayoutCreateInfo(&compute.descriptorSetLayout, 1);
		VK_CHECK_RESULT(vkCreatePipelineLayout(device, &pipelineLayoutCI, nullptr, &compute.pipelineLayout));

		VkComputePipelineCreateInfo pipelineCI = vks::initializers::computePipelineCreateInfo(compute.pipelineLayout, 0);
		pipelineCI.stage = loadShader(getShadersPath() + "stress/fill.comp.spv", VK_SHADER_STAGE_COMPUTE_BIT);
		VK_CHECK_RESULT(vkCreateComputePipelines(device, pipelineCache, 1, &pipelineCI, nullptr, &compute.pipeline));
	}

	// What the device says about its own memory, once at start-up: the sum of the
	// device-local heaps, and the largest of them. The console's telemetry has no
	// VRAM counter, so this line is where a VRAM figure comes from.
	void logMemoryHeaps()
	{
		VkDeviceSize deviceLocalBytes = 0;
		deviceLocalHeapCount = 0;
		largestDeviceLocalHeap = -1;
		VkDeviceSize largest = 0;
		for (uint32_t i = 0; i < deviceMemoryProperties.memoryHeapCount; i++) {
			const VkMemoryHeap& heap = deviceMemoryProperties.memoryHeaps[i];
			if ((heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) == 0) {
				continue;
			}
			deviceLocalHeapCount++;
			deviceLocalBytes += heap.size;
			if (heap.size > largest) {
				largest = heap.size;
				largestDeviceLocalHeap = static_cast<int32_t>(i);
			}
		}
		say("[Stress] device-local heap: %llu MiB in %u heaps",
			static_cast<unsigned long long>(deviceLocalBytes / (1024 * 1024)), deviceLocalHeapCount);

		if (memoryBudgetAvailable && largestDeviceLocalHeap >= 0) {
			sayMemoryBudget();
		}
		else if (memoryBudgetAvailable) {
			say("[Stress] memory budget: VK_EXT_memory_budget is present but there is no device-local heap to report on");
		}
		else {
			say("[Stress] memory budget: VK_EXT_memory_budget is absent on this device, no budget or usage is reported");
		}
	}

	// The budget extension's own figures for the largest device-local heap
	void sayMemoryBudget()
	{
		if (!memoryBudgetAvailable || largestDeviceLocalHeap < 0) {
			return;
		}
		VkPhysicalDeviceMemoryBudgetPropertiesEXT budgetProperties{};
		budgetProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
		VkPhysicalDeviceMemoryProperties2 properties{};
		properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
		properties.pNext = &budgetProperties;
		vkGetPhysicalDeviceMemoryProperties2(physicalDevice, &properties);
		const uint32_t heap = static_cast<uint32_t>(largestDeviceLocalHeap);
		say("[Stress] vram heap=%u budget=%llu usage=%llu MiB",
			heap,
			static_cast<unsigned long long>(budgetProperties.heapBudget[heap] / (1024 * 1024)),
			static_cast<unsigned long long>(budgetProperties.heapUsage[heap] / (1024 * 1024)));
	}

	// Everything this sample holds in device-local memory right now: the two
	// buffers the scene draws from, the fill, and every churn buffer still alive
	uint64_t sampleDeviceLocalMiB()
	{
		VkDeviceSize bytes = fillAllocationSize + instanceBuffer.size + indirectCommandsBuffer.size;
		for (const auto& churnBuffer : churnBuffers) {
			bytes += churnBuffer.size;
		}
		return static_cast<uint64_t>((bytes + (1024 * 1024) - 1) / (1024 * 1024));
	}

	void prepare() override
	{
		VulkanRaytracingSample::prepare();
		loadAssets();
		objectsRequested = static_cast<uint32_t>(objectCount);
		buildSceneData(objectsRequested);
		uploadSceneData();
		prepareUniformBuffers();
		prepareOffscreenFramebuffer();
		setupDescriptors();
		preparePipelines();
		prepareCompute();
		// A title that starts with a fill already set allocates it before its first frame
		fillDirty = fillMiB > 0;
		logMemoryHeaps();
		logStart = std::chrono::steady_clock::now();
		say("[Stress] stress start objects=%u draws=%d shadows=%s fill=%d MiB churn=%d MiB/s ray_query=%s",
			objectsBuilt, drawsPerFrame, shadowModeTag(shadowMode), fillMiB, churnMiB,
			rayQueryAvailable ? "available" : "unavailable");
		if (!rayQueryAvailable) {
			say("[Stress] ray query is unavailable on this device: the combo keeps its entry and reports, and nothing is traced");
		}
		prepared = true;
	}

	void updateLight()
	{
		// The directional light circles the garden, as in shadowmapping
		uniformData.lightPos.x = cos(glm::radians(timer * 360.0f)) * 40.0f;
		uniformData.lightPos.y = -50.0f + sin(glm::radians(timer * 360.0f)) * 20.0f;
		uniformData.lightPos.z = 25.0f + sin(glm::radians(timer * 360.0f)) * 5.0f;
	}

	void updateUniformBuffers()
	{
		uniformData.projection = camera.matrices.perspective;
		uniformData.view = camera.matrices.view;

		updateLight();

		// The per-frame spin the plants' shaders apply (instancing)
		if (!paused) {
			uniformData.locSpeed += frameTimer * 0.35f;
			uniformData.globSpeed += frameTimer * 0.01f;
		}

		const glm::mat4 depthProjection = glm::perspective(glm::radians(lightFOV), 1.0f, zNear, zFar);
		const glm::mat4 depthView = glm::lookAt(glm::vec3(uniformData.lightPos), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		uniformData.depthMVP = depthProjection * depthView;

		// The bias matrix takes the light's clip space to [0,1] for sampling
		const glm::mat4 biasMatrix(
			0.5f, 0.0f, 0.0f, 0.0f,
			0.0f, 0.5f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f,
			0.5f, 0.5f, 0.0f, 1.0f);
		uniformData.lightSpace = biasMatrix * uniformData.depthMVP;

		memcpy(uniformBuffers[currentBuffer].mapped, &uniformData, sizeof(uniformData));

		compute.uniformData.elementCount = static_cast<uint32_t>(compute.fill.size / sizeof(glm::uvec4));
		compute.uniformData.frame = compute.frame++;
		memcpy(compute.uniformBuffers[currentBuffer].mapped, &compute.uniformData, sizeof(compute.uniformData));
	}

	void buildComputeCommandBuffer(VkCommandBuffer cmdBuffer)
	{
		if (compute.fill.size == 0) {
			return;
		}

		// The element count is taken from the buffer this frame will write, not
		// from the one updateUniformBuffers saw: the fill can be rebuilt after it
		compute.uniformData.elementCount = static_cast<uint32_t>(compute.fill.size / sizeof(glm::uvec4));
		memcpy(compute.uniformBuffers[currentBuffer].mapped, &compute.uniformData, sizeof(compute.uniformData));

		// The previous frame's dispatch may still be writing: order this one after
		// it, and the next frame after this one
		VkBufferMemoryBarrier barrier{};
		barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
		barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.buffer = compute.fill.buffer;
		barrier.offset = 0;
		barrier.size = compute.fill.size;
		vkCmdPipelineBarrier(cmdBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &barrier, 0, nullptr);

		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
		vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipelineLayout, 0, 1, &compute.descriptorSets[currentBuffer], 0, nullptr);

		const uint32_t elementCount = compute.uniformData.elementCount;
		const uint32_t workgroupCount = std::min((elementCount + 63) / 64, 65535u);
		vkCmdDispatch(cmdBuffer, workgroupCount, 1, 1);

		vkCmdPipelineBarrier(cmdBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &barrier, 0, nullptr);
	}

	// The touch: one dispatch of the fill's pipeline over the fresh buffer, so the
	// memory is committed rather than a lazy allocation. A churn buffer is freed
	// two rounds after it was touched, and a round runs at most once a frame, so
	// the fence prepareFrame waits on has already seen that frame complete.
	void buildChurnTouchCommandBuffer(VkCommandBuffer cmdBuffer, uint32_t slot)
	{
		const ChurnBuffer& churnBuffer = churnBuffers[slot];
		if (churnBuffer.buffer == VK_NULL_HANDLE) {
			return;
		}

		VkBufferMemoryBarrier barrier{};
		barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
		barrier.srcAccessMask = 0;
		barrier.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.buffer = churnBuffer.buffer;
		barrier.offset = 0;
		barrier.size = churnBuffer.size;
		vkCmdPipelineBarrier(cmdBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &barrier, 0, nullptr);

		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
		vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipelineLayout, 0, 1, &compute.churnDescriptorSets[slot], 0, nullptr);

		const uint32_t elementCount = static_cast<uint32_t>(churnBuffer.size / sizeof(glm::uvec4));
		const uint32_t workgroupCount = std::min((elementCount + 63) / 64, 65535u);
		vkCmdDispatch(cmdBuffer, workgroupCount, 1, 1);
	}

	void recordShadowMapPass(VkCommandBuffer cmdBuffer)
	{
		VkClearValue clearValue{};
		clearValue.depthStencil = { 1.0f, 0 };

		VkRenderPassBeginInfo renderPassBeginInfo = vks::initializers::renderPassBeginInfo();
		renderPassBeginInfo.renderPass = offscreenPass.renderPass;
		renderPassBeginInfo.framebuffer = offscreenPass.frameBuffer;
		renderPassBeginInfo.renderArea.extent.width = offscreenPass.width;
		renderPassBeginInfo.renderArea.extent.height = offscreenPass.height;
		renderPassBeginInfo.clearValueCount = 1;
		renderPassBeginInfo.pClearValues = &clearValue;

		vkCmdBeginRenderPass(cmdBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

		VkViewport viewport = vks::initializers::viewport((float)offscreenPass.width, (float)offscreenPass.height, 0.0f, 1.0f);
		vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);
		VkRect2D scissor = vks::initializers::rect2D(offscreenPass.width, offscreenPass.height, 0, 0);
		vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);

		// Avoid shadow mapping artifacts (polygon offset)
		vkCmdSetDepthBias(cmdBuffer, depthBiasConstant, 0.0f, depthBiasSlope);

		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines.shadow);
		vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[currentBuffer], 0, nullptr);

		VkDeviceSize offsets[1] = { 0 };
		vkCmdBindVertexBuffers(cmdBuffer, 0, 1, &models.plants.vertices.buffer, offsets);
		vkCmdBindVertexBuffers(cmdBuffer, 1, 1, &instanceBuffer.buffer, offsets);
		vkCmdBindIndexBuffer(cmdBuffer, models.plants.indices.buffer, 0, VK_INDEX_TYPE_UINT32);

		if (vulkanDevice->features.multiDrawIndirect) {
			vkCmdDrawIndexedIndirect(cmdBuffer, indirectCommandsBuffer.buffer, 0, indirectDrawCount, sizeof(VkDrawIndexedIndirectCommand));
		}
		else {
			for (uint32_t i = 0; i < indirectDrawCount; i++) {
				vkCmdDrawIndexedIndirect(cmdBuffer, indirectCommandsBuffer.buffer, i * sizeof(VkDrawIndexedIndirectCommand), 1, sizeof(VkDrawIndexedIndirectCommand));
			}
		}

		vkCmdEndRenderPass(cmdBuffer);
	}

	VkPipeline plantsPipeline(int32_t mode)
	{
		if (mode == shadowMap) {
			return pipelines.plantsShadowMap;
		}
		if (mode == shadowRay) {
			return pipelines.plantsRayQuery;
		}
		return pipelines.plants;
	}

	VkPipeline groundPipeline(int32_t mode)
	{
		if (mode == shadowMap) {
			return pipelines.groundShadowMap;
		}
		if (mode == shadowRay) {
			return pipelines.groundRayQuery;
		}
		return pipelines.ground;
	}

	// What is actually drawn: a ray query that failed or is unsupported renders
	// without shadows, and the window says why
	int32_t effectiveShadowMode()
	{
		if (shadowMode == shadowRay && (!rayQueryAvailable || rayQueryFailed)) {
			return shadowOff;
		}
		return shadowMode;
	}

	const char* shadowModeTag(int32_t mode)
	{
		switch (mode) {
		case shadowMap:
			return "map";
		case shadowRay:
			return "ray";
		default:
			return "off";
		}
	}

	void drawScene(VkCommandBuffer cmdBuffer, int32_t mode)
	{
		VkDeviceSize offsets[1] = { 0 };
		vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[currentBuffer], 0, nullptr);

		// Skysphere (backdrop)
		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines.skysphere);
		vkCmdDraw(cmdBuffer, 3, 1, 0, 0);

		// Ground
		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, groundPipeline(mode));
		models.ground.draw(cmdBuffer);

		// The plants, by the indirect commands in the GPU buffer
		vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, plantsPipeline(mode));
		vkCmdBindVertexBuffers(cmdBuffer, 0, 1, &models.plants.vertices.buffer, offsets);
		vkCmdBindVertexBuffers(cmdBuffer, 1, 1, &instanceBuffer.buffer, offsets);
		vkCmdBindIndexBuffer(cmdBuffer, models.plants.indices.buffer, 0, VK_INDEX_TYPE_UINT32);

		if (vulkanDevice->features.multiDrawIndirect) {
			vkCmdDrawIndexedIndirect(cmdBuffer, indirectCommandsBuffer.buffer, 0, indirectDrawCount, sizeof(VkDrawIndexedIndirectCommand));
		}
		else {
			for (uint32_t i = 0; i < indirectDrawCount; i++) {
				vkCmdDrawIndexedIndirect(cmdBuffer, indirectCommandsBuffer.buffer, i * sizeof(VkDrawIndexedIndirectCommand), 1, sizeof(VkDrawIndexedIndirectCommand));
			}
		}
	}

	void buildCommandBuffer()
	{
		// The frame's object count was read once, in the window's submission: this
		// is the value the scene is rebuilt from, so the window, this build and the
		// klog line can never name different counts. Both rebuilds wait for the GPU
		// to be done with the old buffers.
		if (objectsRequested != objectsBuilt) {
			rebuildSceneBuffers(objectsRequested);
		}
		if (fillDirty) {
			rebuildFillBuffer();
		}
		// The acceleration structure must exist (or have failed) before the
		// frame decides which pipelines it can use
		ensureRayTracingScene();
		const int32_t mode = effectiveShadowMode();

		VkCommandBuffer cmdBuffer = drawCmdBuffers[currentBuffer];

		VkCommandBufferBeginInfo cmdBufInfo = vks::initializers::commandBufferBeginInfo();
		VK_CHECK_RESULT(vkBeginCommandBuffer(cmdBuffer, &cmdBufInfo));

		// The compute fill runs before the scene, in this frame's command buffer
		buildComputeCommandBuffer(cmdBuffer);

		// A round's fresh buffer is touched once, so its pages are really there
		if (churnTouchSlot >= 0) {
			buildChurnTouchCommandBuffer(cmdBuffer, static_cast<uint32_t>(churnTouchSlot));
			churnTouchSlot = -1;
		}

		if (mode == shadowMap) {
			recordShadowMapPass(cmdBuffer);
		}

		VkClearValue clearValues[2]{};
		clearValues[0].color = { { 0.18f, 0.27f, 0.5f, 0.0f } };
		clearValues[1].depthStencil = { 1.0f, 0 };

		VkRenderPassBeginInfo renderPassBeginInfo = vks::initializers::renderPassBeginInfo();
		renderPassBeginInfo.renderPass = renderPass;
		renderPassBeginInfo.renderArea.extent.width = width;
		renderPassBeginInfo.renderArea.extent.height = height;
		renderPassBeginInfo.clearValueCount = 2;
		renderPassBeginInfo.pClearValues = clearValues;
		renderPassBeginInfo.framebuffer = frameBuffers[currentImageIndex];

		vkCmdBeginRenderPass(cmdBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

		VkViewport viewport = vks::initializers::viewport((float)width, (float)height, 0.0f, 1.0f);
		vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);
		VkRect2D scissor = vks::initializers::rect2D(width, height, 0, 0);
		vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);

		// The same scene, recorded as many times as the settings ask: the GPU
		// does the vertex and fragment work of every copy
		for (int32_t draw = 0; draw < drawsPerFrame; draw++) {
			drawScene(cmdBuffer, mode);
		}

		VulkanExampleBase::drawUI(cmdBuffer);

		vkCmdEndRenderPass(cmdBuffer);

		VK_CHECK_RESULT(vkEndCommandBuffer(cmdBuffer));
	}

	// One klog line a second: what the settings ask for and what was measured
	void logStress()
	{
		framesLogged++;
		logFrames++;
		const auto now = std::chrono::steady_clock::now();
		const double elapsed = std::chrono::duration<double>(now - logStart).count();
		if (elapsed < 1.0) {
			return;
		}
		const uint64_t fps = static_cast<uint64_t>(std::llround(static_cast<double>(logFrames) / elapsed));
		say("[Stress] stress frames=%llu objects=%u draws=%d shadows=%s fill_mib=%d fps=%llu fill_alloc=%u churn=%d",
			static_cast<unsigned long long>(framesLogged),
			objectsBuilt,
			drawsPerFrame,
			shadowModeTag(effectiveShadowMode()),
			fillMiB,
			static_cast<unsigned long long>(fps),
			fillMiBAllocated,
			churnMiB);
		// The device's own VRAM figure, when it has one to give
		sayMemoryBudget();
		logStart = now;
		logFrames = 0;
	}

	virtual void render() override
	{
		if (!prepared) {
			return;
		}
		VulkanExampleBase::prepareFrame();
		// A churn round waits for the fence prepareFrame just passed, so the
		// allocation it frees is not one a frame in flight still reads
		updateChurn();
		updateUniformBuffers();
		buildCommandBuffer();
		VulkanExampleBase::submitFrame();
		logStress();
	}

	virtual void OnUpdateUIOverlay(vks::UIOverlay *overlay) override
	{
		if (overlay->header("Stress")) {
			// The one read of the slider this frame: everything below - the rebuild,
			// the numbers in this window and the klog line - goes by it
			overlay->sliderInt("Objects", &objectCount, objectsMin, objectsMax);
			objectsRequested = static_cast<uint32_t>(objectCount);
			overlay->sliderInt("Draws per frame", &drawsPerFrame, drawsMin, drawsMax);

			static const std::vector<std::string> shadowModes = { "off", "shadow map", "ray query" };
			const int32_t previousShadowMode = shadowMode;
			overlay->comboBox("Shadows", &shadowMode, shadowModes);
			// A new selection of ray query builds the structure from the scene's
			// current pose, so the shadows start out matching the animation
			if (shadowMode == shadowRay && previousShadowMode != shadowRay) {
				tlasStale = true;
			}

			if (overlay->sliderInt("Compute fill MiB", &fillMiB, 0, fillMaxMiB)) {
				fillDirty = true;
			}
			// A fresh device-local buffer a second while this is above 0
			overlay->sliderInt("Churn MiB/s", &churnMiB, 0, churnMaxMiB);
			overlay->checkBox("Churn always", &churnAlways);

			if (fillClamped) {
				overlay->text("Fill: %d MiB asked for, %u MiB allocated", fillMiB, fillMiBAllocated);
			}
			else if (fillMiBAllocated > 0) {
				overlay->text("Fill: %u MiB in a device-local storage buffer", fillMiBAllocated);
			}
			overlay->text("Churn: %d MiB/s, %llu rounds, %llu failures", churnMiB,
				static_cast<unsigned long long>(churnRounds),
				static_cast<unsigned long long>(churnFailures));
			overlay->text("VRAM: %llu MiB", static_cast<unsigned long long>(sampleDeviceLocalMiB()));

			if (rayQueryFailed) {
				overlay->text("Ray query failed: %s", rayQueryFailure.c_str());
			}
			else if (!rayQueryAvailable) {
				overlay->text("Ray query unavailable on this device: rendering without shadows");
			}
			else if (shadowMode == shadowRay && tlasBuilt) {
				overlay->text("Ray query: built over %u objects (not alpha tested)", tlasObjects);
			}
		}
		if (overlay->header("Statistics")) {
			overlay->text("%u fps", lastFPS);
			// The count this frame builds and logs, never a value the slider has
			// moved on from since
			overlay->text("Objects: %u in %u indirect commands", objectsRequested, indirectDrawCount);
		}
	}
};

VULKAN_EXAMPLE_MAIN()
