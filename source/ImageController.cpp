/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageController.cpp
 * @brief Click and drag interaction definition for image targets
 */

#include "pch.hpp"             // Precompiled header

#include "ImageController.hpp" // Main header

namespace roulette {
	ImageControllerFrame ImageController::Update(const std::vector<ImageTarget>& targets,
		float cursor_x_px, float cursor_y_px, bool pressed, bool capture_mouse) {
		ImageControllerFrame frame;
		frame.just_pressed = pressed && !_pressed_last_frame;
		frame.just_released = !pressed && _pressed_last_frame;

		auto make_event = [&](ImageInteractionEvent::Type type, const ActiveTarget& target) {
			frame.event = ImageInteractionEvent{
				type,
				target.id,
				target.sprite,
				target.bounds,
				cursor_x_px,
				cursor_y_px
			};
		};

		if (frame.just_pressed && !capture_mouse) {
			for (auto target = targets.rbegin(); target != targets.rend(); ++target) {
				// clang-format off
				if (target->enabled && target->sprite != nullptr &&
					(target->clickable || target->draggable) &&
					HitTest(*target->sprite, target->bounds, cursor_x_px, cursor_y_px)) {
					_active_target = ActiveTarget{
						target->id,
						target->sprite,
						target->bounds,
						target->clickable,
						target->draggable
					};

					_press_x_px = cursor_x_px;
					_press_y_px = cursor_y_px;
					_dragging = false;
					make_event(ImageInteractionEvent::Type::Pressed, *_active_target);
					break;
				}
				// clang-format on
			}
		}

		if (pressed && _active_target) {
			const float dx = cursor_x_px - _press_x_px;
			const float dy = cursor_y_px - _press_y_px;

			if (!_dragging && _active_target->draggable && dx * dx + dy * dy >= default_drag_threshold * default_drag_threshold) {
				_dragging = true;
				make_event(ImageInteractionEvent::Type::DragStarted, *_active_target);
			} else if (_dragging) {
				make_event(ImageInteractionEvent::Type::Dragging, *_active_target);
			}
		} else if (frame.just_released && _active_target) {
			if (_dragging) {
				make_event(ImageInteractionEvent::Type::DragReleased, *_active_target);
			} else if (_active_target->clickable &&
					   HitTest(*_active_target->sprite, _active_target->bounds,
						   cursor_x_px, cursor_y_px)) {
				make_event(ImageInteractionEvent::Type::Clicked, *_active_target);
			}

			_active_target.reset();
			_dragging = false;
		}

		frame.target_active = _active_target.has_value();
		_pressed_last_frame = pressed;
		return frame;
	}

	bool ImageController::HitTest(const ImageSprite& sprite, const Rect& bounds,
		float cursor_x_px, float cursor_y_px) noexcept {
		if (bounds.width <= 0.0F || bounds.height <= 0.0F || !bounds.contains(cursor_x_px, cursor_y_px)) {
			return false;
		}

		const float u = (cursor_x_px - bounds.x) / bounds.width;
		const float v = (cursor_y_px - bounds.y) / bounds.height;
		return sprite.GetTexture().IsVisibleAt(u, v);
	}

	void ImageController::Reset(bool pressed) noexcept {
		_active_target.reset();
		_press_x_px = 0.0F;
		_press_y_px = 0.0F;
		_dragging = false;
		_pressed_last_frame = pressed;
	}
} // namespace roulette
