#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace visualizer::transport
{
class AudioRingBuffer
{
public:
  explicit AudioRingBuffer(std::size_t capacityFrames, std::size_t channels);

  std::size_t capacityFrames() const noexcept;
  std::size_t channels() const noexcept;

  // Placeholder API for Week 1 app-only flow.
  void pushInterleaved(std::span<const float> samples);
  [[nodiscard]] std::vector<float> readLatestInterleaved(std::size_t maxFrames) const;

private:
  std::size_t m_capacityFrames;
  std::size_t m_channels;
  std::vector<float> m_storage;
};
} // namespace visualizer::transport
