#include "RendererContext.h"
#include "TerrainChunk.h" // For terrainHeight. Might be overkill, could remove
#include "Camera.h"
#include <glm/ext/matrix_transform.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>

void Camera::lookAt(glm::vec3 pos, glm::vec3 target, glm::vec3 up) {
  position = pos;
  view = glm::lookAt(pos, target, up);
}


// NOTE: This could probably be optimized as im recalculating front all the time
// Which uses cos. Probably a better solution
// Move the camera in local XYZ
void Camera::move(glm::vec3 move_by) { 
  // Find all relative directions
  glm::vec3 front = getForward();
  glm::vec3 right = normalize(cross(front, glm::vec3(0.0, 1.0, 0.0)));
  glm::vec3 up = normalize(cross(right, front));

  // Move in each axis after the rotation
  position += right * move_by.x;
  position += up * move_by.y;
  position -= front * move_by.z;

  // Always look in front, not specifically AT some place
  view = glm::lookAt(position, position + front, glm::vec3(0.0, 1.0, 0.0));
}

// Calculate the rotation of the camera via pitch and yaw
void Camera::rotateCamera(float by_yaw, float by_pitch) {
  // Update the internal variables
  yaw += by_yaw;
  pitch += by_pitch;

  glm::vec3 front =
    normalize(
      glm::vec3(
        cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
        sin(glm::radians(pitch)),
        sin(glm::radians(yaw)) * cos(glm::radians(pitch))
      )
    );
  lookAt(position, position + front, glm::vec3(0.0, 1.0, 0.0));
}
// Process input with delta time. Using OS KeyCallbacks behaves
// like typing so we dont want that for movement
void Camera::processFly(float delta_time) {
  RendererContext& renderctx = RendererContext::get();
  
  float moveSpeed = 50.0f * delta_time;
  if (glfwGetKey(renderctx.window, GLFW_KEY_LEFT_SHIFT)) {
    moveSpeed *= 2.0;
  }
  if (glfwGetKey(renderctx.window, GLFW_KEY_W) == GLFW_PRESS) {
    move(glm::vec3(0.0, 0.0, -1.0 * moveSpeed));
  }
  if (glfwGetKey(renderctx.window, GLFW_KEY_S) == GLFW_PRESS) {
    move(glm::vec3(0.0, 0.0, 1.0 * moveSpeed));
  }
  if (glfwGetKey(renderctx.window, GLFW_KEY_A) == GLFW_PRESS) {
    move(glm::vec3(-1.0 * moveSpeed, 0.0, 0.0));
  }
  if (glfwGetKey(renderctx.window, GLFW_KEY_D) == GLFW_PRESS) {
    move(glm::vec3(1.0 * moveSpeed, 0.0, 0.0));
  }
}

//Process Fly, but with gravity and collision check against ground
void Camera::processWalk(float delta_time) {
    RendererContext& renderctx = RendererContext::get();

    float acceleration = 50.0f;
    float maxSpeed = 20.0f; // Due to friction always being applied, accel has to be real high to even reach this
    float jumpSpeed = 10.0f;
    float friction = 20.0f;
    glm::vec3 direction = glm::vec3(0.0);
    

    if (glfwGetKey(renderctx.window, GLFW_KEY_LEFT_SHIFT)) {
        acceleration *= 2.0;
        maxSpeed *= 2.0;
    }

    glm::vec3 originalForward = getForward();
    glm::vec3 forward = glm::normalize(glm::vec3(originalForward.x, 0.0, originalForward.z)); // Scrap the Y, so we cant fly
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0, 1.0, 0.0)));
    
    if (glfwGetKey(renderctx.window, GLFW_KEY_W) == GLFW_PRESS) direction += forward;
    if (glfwGetKey(renderctx.window, GLFW_KEY_S) == GLFW_PRESS) direction -= forward;
    if (glfwGetKey(renderctx.window, GLFW_KEY_D) == GLFW_PRESS) direction += right;
    if (glfwGetKey(renderctx.window, GLFW_KEY_A) == GLFW_PRESS) direction -= right;
    if (glm::length(direction) > 0.0f) direction = glm::normalize(direction);

    bool hasInput = 0.0f < glm::length(direction);
    if (onGround) {
      
      // Calculate new cameraVelocity
      glm::vec3 horizontalVelocity = glm::vec3(cameraVelocity.x, 0.0, cameraVelocity.z);
      horizontalVelocity += direction * acceleration * delta_time; 
    
      // Dont go over speed limit
      if (glm::length(horizontalVelocity) >= maxSpeed)
        horizontalVelocity = glm::normalize(horizontalVelocity) * maxSpeed;
      // Add friction to the movement to make it less glidy
      horizontalVelocity *= std::max(0.0f, 1.0f - (hasInput ? friction * 0.3f : friction) * delta_time);

      // If on the ground, add the movement
      cameraVelocity.x = horizontalVelocity.x;
      cameraVelocity.z = horizontalVelocity.z;

      // Jump
      if (glfwGetKey(renderctx.window, GLFW_KEY_SPACE) == GLFW_PRESS) {
          cameraVelocity.y = jumpSpeed;
          onGround = false;
      }
    }

    cameraVelocity.y += GRAVITY * delta_time;    
    glm::vec3 newPos = position + cameraVelocity * delta_time;

    float groundY = terrainHeight(newPos.x, newPos.z) + CAMERA_HEIGHT;
    float fallingEpsilon = 0.1f; // Without this, you constantly start falling, making controls feel horrible
    if (newPos.y <= groundY) {
      newPos.y = groundY;
      if (cameraVelocity.y < 0.0f) cameraVelocity.y = 0.0f;
      onGround = true;
    } else if ((newPos.y - groundY) > fallingEpsilon) {
      onGround = false;
    }
    
    // Move camera
    lookAt(newPos, newPos + originalForward, glm::vec3(0.0, 1.0, 0.0));
}
