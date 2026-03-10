#include "Camera.hpp"

namespace gps {
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, cameraUp));
    }

    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 nextPosition = cameraPosition;
        switch (direction) {
            case MOVE_FORWARD:
                nextPosition += cameraFrontDirection * speed;
                break;
            case MOVE_BACKWARD:
                nextPosition -= cameraFrontDirection * speed;
                break;
            case MOVE_RIGHT:
                nextPosition += cameraRightDirection * speed;
                break;
            case MOVE_LEFT:
                nextPosition -= cameraRightDirection * speed;
                break;
        }
        if (!noClip) {
            nextPosition.y = groundHeight + eyeHeight;
        }
        cameraPosition = nextPosition;
        this->cameraTarget = cameraPosition + cameraFrontDirection;
    }

    void Camera::setPosition(glm::vec3 newPos) {
        this->cameraPosition = newPos;
    }

    void Camera::lookAt(glm::vec3 target) {
        this->cameraFrontDirection = glm::normalize(target - this->cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0, 1, 0)));
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    void Camera::rotate(float pitch, float yaw) {
        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        this->cameraFrontDirection = glm::normalize(direction);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
    }

    float Camera::getYaw() {
        return glm::degrees(atan2(cameraFrontDirection.z, cameraFrontDirection.x));
    }

    float Camera::getPitch() {
        return glm::degrees(asin(cameraFrontDirection.y));
    }

}
