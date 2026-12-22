#pragma once
#include <functional>
#include <memory>

namespace pukey::app {

class Hub {
 public:
  Hub();
  ~Hub();
  Hub(const Hub&) = delete;
  Hub& operator=(const Hub&) = delete;

  // request_unload is called from the render thread when the player has pressed "Unload the hub".
  [[nodiscard]] bool start(std::function<void()> request_unload);
  void stop();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace pukey::app
