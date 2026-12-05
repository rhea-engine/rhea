/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#define NOMINMAX
#include <Rhea/Controller/SpectatorController.h>
#include <Rhea/Core/Item.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Core/Camera.h>
#include <Rhea/EventInput.h>
#include <Psio/Log.h>
#include <Rhea/Physics/PhysicsService.h>
#include <Rhea/Physics/PhysicsManagerService.h>
#include <Math/Math.h>
#include <algorithm>
#include <cmath>

namespace rhea
{
	static math::Quaternion getCameraAxisRotation(Camera* camera)
	{
		if (camera->getForwardAxis() == Camera::CameraForwardAxis::NegativeZ)
			return math::Quaternion(0.0f, 0.0f, 1.0f, 0.0f); // 180° about local Y

		return math::Quaternion::IDENTITY;
	}

	float SpectatorController::getHorizontalInputSign() const
	{
		// The camera's 180-degree yaw preserves the viewing direction and reverses screen right.
		return m_view && m_view->getForwardAxis() == Camera::CameraForwardAxis::NegativeZ ? -1.0f : 1.0f;
	}

	void SpectatorController::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, simpleparser::Variant> values)
	{
		BasicController::setup(app, attributes, values);

		m_side_step = getValue("side_step", 0.5f);
		m_orbit_enabled = getValue("orbit_enabled", false);
	}

	void SpectatorController::onActivate()
	{
		BasicController::onActivate();
		if (m_orbit_enabled) {
			// register event handler for input
			if (!m_app->getUnitTree()->hasEventHandler("input", this)) {
				m_app->getUnitTree()->registerEventHandler("input", this, [this](Event* e, Unit* u) {
					return onInput(e, u);
					});
			}
		}
	}

	void SpectatorController::onDeactivate()
	{
		setCamera(nullptr);
		BasicController::onDeactivate();
		if (m_orbit_enabled && m_app->getUnitTree()->hasEventHandler("input", this)) {
			m_app->getUnitTree()->unregisterEventHandler("input", this);
		}
	}

	bool SpectatorController::onUnhandledInput(Event* ev, Unit* unit)
	{
		// safety check
		if (!m_target)
			return false;

		EventInput* e = (EventInput*)ev;		
		const auto& input_event = e->getEvent();

		// handle actions for the camera (if the camera moves independend of the target)

		if (e->isAction("cam_move_left")) {
			m_camera_slide = -m_side_step;
			m_orbit_recentering = false;
		}
		else if (e->isAction("cam_move_right")) {
			m_camera_slide = m_side_step;
			m_orbit_recentering = false;
		}
		else if (input_event.type == InputEventType::MouseWheel) {
			// mouse wheel zoom
			float wheel = static_cast<float>(input_event.wheelY);

			if (wheel != 0.0f)
			{
				// Positives Mausrad: hineinzoomen
				float direction = wheel > 0.0f ? -1.0f : 1.0f;

				m_zoom_distance = std::clamp(m_zoom_distance + direction * m_zoom_step, m_zoom_min, m_zoom_max);
			}
		}
		else if (m_orbit_enabled && m_view && !m_orbit_dragging &&
			!e->getTarget() && input_event.isMousePressed(MouseButton::Left)) {
			// start orbit drag
			m_orbit_dragging = true;
			m_orbit_mouse_x = input_event.x;
			m_orbit_mouse_y = input_event.y;
			m_orbit_recentering = false;
			ev->stopPropagation();
			return false;
		}
		return BasicController::onUnhandledInput(ev, unit);
	}

	bool SpectatorController::orbitCamera(float dx, float dy)
	{
		if (dx == 0.0f && dy == 0.0f)
			return false;

		constexpr float radians_per_pixel = 0.005f;
		constexpr float max_pitch = 85.0f * math::degToRad;
		m_orbit_yaw = std::remainder(m_orbit_yaw - dx * getHorizontalInputSign() * radians_per_pixel, 2.0f * math::pi);
		m_orbit_pitch = std::clamp(m_orbit_pitch + dy * radians_per_pixel, -max_pitch, max_pitch);
		return true;
	}

	bool SpectatorController::onInput(Event* ev, Unit*)
	{
		if (!m_orbit_dragging)
			return false;

		const auto& input_event = static_cast<EventInput*>(ev)->getEvent();
		if (!m_orbit_enabled || !m_target || !m_view || input_event.isMouseReleased(MouseButton::Left)) {
			m_orbit_dragging = false;
			return false;
		}
		if (!input_event.isMouseMoved())
			return false;

		const int dx = input_event.x - m_orbit_mouse_x;
		const int dy = input_event.y - m_orbit_mouse_y;
		m_orbit_mouse_x = input_event.x;
		m_orbit_mouse_y = input_event.y;
		if (orbitCamera(static_cast<float>(dx), static_cast<float>(dy)))
			ev->stopPropagation();
		return false;
	}

	void SpectatorController::ready()
	{
		BasicController::ready();

		// add relative position of view
		auto it = m_values.find("position");
		if (it != m_values.end())
			m_follow_offset = math::Vector3(it->second[0], it->second[1], it->second[2]);
		else
			m_follow_offset = math::Vector3(0.0f, 1.7f, -3.0f);

		math::Vector3 initial_arm(m_follow_offset.x, 0.0f, m_follow_offset.z);

		float initial_distance = initial_arm.length();
		m_zoom_max = std::max(m_zoom_max, initial_distance);
		m_zoom_min = std::min(m_zoom_min, initial_distance);
		m_zoom_distance = std::clamp(initial_arm.length(), m_zoom_min, m_zoom_max);
	}

	void SpectatorController::setCamera(Camera* camera)
	{
		const float previous_input_sign = getHorizontalInputSign();
		if (m_view != camera) {
			m_orbit_dragging = false;
			m_orbit_yaw = 0.0f;
			m_orbit_pitch = 0.0f;
			m_orbit_recentering = false;
		}
		if (m_view)
			m_view->unregisterEventHandler("delete", this);
		m_view = camera;
		const float input_sign = getHorizontalInputSign();
		if (m_target && previous_input_sign != input_sign) {
			if (m_move.x != 0.0f)
				m_target->setMovement({m_move.x * input_sign, m_move.y, m_move.z});
			if (m_turn != 0.0f)
				m_target->setTurn(m_turn * input_sign);
		}
		if (m_view)
			m_view->registerEventHandler("delete", this, [this](Event*, Unit*) {
				setCamera(nullptr);
				return false;
				});
	}

	math::Vector3 SpectatorController::getCameraLocalOffset() const
	{
		math::Vector3 arm(m_follow_offset.x, 0.0f, m_follow_offset.z);
		if (arm.length() > 0.0f) {
			arm.normalize();
			arm *= m_zoom_distance;
		}

		return math::Vector3(arm.x + m_camera_slide * getHorizontalInputSign(), m_follow_offset.y, arm.z);
	}

	void SpectatorController::updateCamera(float delta)
	{
		if (!m_target || !m_view)
			return;

		const Position& target_pos = m_target->getTransform()->getWorldPosition();

		math::Vector3 target_world = target_pos.getTranslation();
		math::Quaternion target_rot = target_pos.getRotation();

		Position camera_world_pose;
		math::Vector3 camera_world;
		math::Vector3 camera_pivot;
		math::Vector3 orbit_direction;

		// camera zoom
		const math::Vector3 local_offset = getCameraLocalOffset();

		if (m_orbit_enabled) {
			math::Vector3 follow_arm(m_follow_offset.x, 0.0f, m_follow_offset.z);
			if (follow_arm == math::Vector3::ZERO)
				follow_arm = -math::Vector3::UNIT_Z;
			if (m_follow_rotation)
				follow_arm = target_rot * follow_arm;

			// Apply the mouse yaw relative to the current follow direction.
			const float yaw = std::atan2(follow_arm.x, follow_arm.z) + m_orbit_yaw;
			const float sin_yaw = std::sin(yaw);
			const float cos_yaw = std::cos(yaw);
			const float horizontal = std::cos(m_orbit_pitch);
			orbit_direction = math::Vector3(horizontal * sin_yaw, std::sin(m_orbit_pitch), horizontal * cos_yaw);
			const math::Vector3 camera_right(-cos_yaw, 0.0f, sin_yaw);
			camera_pivot = target_world + math::Vector3(0.0f, m_follow_offset.y, 0.0f);
			camera_world = camera_pivot + orbit_direction * m_zoom_distance + camera_right * (m_camera_slide * getHorizontalInputSign());
		}
		else if (m_follow_rotation) {
			// Both the follow position and the collision pivot are expressed in
			// target-local space when the camera follows the target rotation.
			camera_world = target_world + target_rot * local_offset;
			camera_pivot = target_world + target_rot * math::Vector3(0.0f, local_offset.y, 0.0f);
		}
		else {			
			// Keep both positions in world space when target rotation is ignored.
			camera_world = target_world + local_offset;
			camera_pivot = target_world + math::Vector3(0.0f, local_offset.y, 0.0f);
		}

		math::Vector3 direction = camera_world - camera_pivot;
		float desired_distance = direction.length();
		if (desired_distance > 0.0f)
		{
			direction.normalize();

			auto* physics_manager = m_app->getService<PhysicsManagerService>();
			auto* physics = physics_manager ? physics_manager->getPhysicsService() : nullptr;
			PhysicsService::PhysicsQueryHit hit;

			if (physics && physics->sphereCast(camera_pivot, camera_world, m_camera_collision_radius, hit, m_target))
			{
				float safe_distance = std::max(0.0f, hit.distance - m_camera_collision_padding);
				camera_world = camera_pivot + direction * safe_distance;
			}
		}

		if (m_orbit_enabled) {
			// Keep aiming along the requested arm even if collision puts the camera at the pivot.
			const math::Vector3 forward = desired_distance > 0.0f ? -direction : -orbit_direction;
			const math::Vector3 right = math::Vector3::UNIT_Y.crossProduct(forward).normalizedCopy();
			const math::Vector3 up = forward.crossProduct(right);
			camera_world_pose.setOrientation(math::Quaternion(right, up, forward) * getCameraAxisRotation(m_view));
			camera_world_pose.setPosition(camera_world);
		}
		else if (m_follow_rotation) {
			// Change position vector based on target's orientation & scale			
			camera_world_pose.setOrientation(target_rot * getCameraAxisRotation(m_view));
			camera_world_pose.setPosition(camera_world);
		}
		else {
			// Just change position vector based on target's position, ignore rotation
			camera_world_pose.setPosition(camera_world);
			camera_world_pose.lookAt(camera_pivot, math::Vector3::UNIT_Z);
			camera_world_pose.setOrientation(camera_world_pose.getRotation() * getCameraAxisRotation(m_view));
		}
		m_view->setWorldPosition(camera_world_pose);
	}

	bool SpectatorController::setCameraWorldPose(const Position& pose)
	{
		if (!m_target || !m_view || !m_follow_rotation || m_orbit_enabled)
			return false;

		const auto target_rotation = pose.getRotation() * getCameraAxisRotation(m_view);
		const auto target_position = pose.getTranslation() - target_rotation * getCameraLocalOffset();

		Position target_pose = m_target->getTransform()->getWorldPosition();
		target_pose.setOrientation(target_rotation);
		target_pose.setPosition(target_position);

		m_target->setWorldPosition(target_pose);
		updateCamera(0.0f);
		return true;
	}

	void SpectatorController::recenterOrbit()
	{
		if (m_orbit_enabled && !m_orbit_dragging)
			m_orbit_recentering = true;
	}

	void SpectatorController::updateOrbitRecenter(float delta)
	{
		if (!m_orbit_recentering)
			return;

		constexpr float speed = 10.0f;
		constexpr float angle_epsilon = 0.1f * math::degToRad;
		const float remaining = std::exp(-speed * delta);

		m_orbit_yaw *= remaining;
		m_orbit_pitch *= remaining;

		if (std::abs(m_orbit_yaw) < angle_epsilon &&
			std::abs(m_orbit_pitch) < angle_epsilon) {
			m_orbit_yaw = 0.0f;
			m_orbit_pitch = 0.0f;
			m_orbit_recentering = false;
		}
	}

	void SpectatorController::onFrame(float delta)
	{
		BasicController::onFrame(delta);
		updateCamera(delta);
		updateOrbitRecenter(delta);
	}

	void SpectatorController::setPosition(math::Vector3 position)
	{
		if (!m_view)
			return;

		Position pos;
		pos.setPosition(position);
		m_view->setWorldPosition(pos);

	}

	void SpectatorController::lookAt(math::Vector3& target)
	{
		if (!m_view)
			return;

		Position pos = m_view->getTransform()->getWorldPosition();
		pos.lookAt(target, math::Vector3::UNIT_Z * getHorizontalInputSign());
		m_view->setWorldPosition(pos);
	}
}
