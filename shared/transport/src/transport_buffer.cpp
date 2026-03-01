#include "transport_buffer.h"

#include <algorithm>

namespace visualizer::transport
{
AudioRingBuffer::AudioRingBuffer(const std::size_t capacityFrames, const std::size_t channels)
  : m_capacityFrames(capacityFrames),
    m_channels(channels),
    m_storage(capacityFrames * channels, 0.0F)
{
}

std::size_t AudioRingBuffer::capacityFrames() const noexcept
{
  return m_capacityFrames;
}

std::size_t AudioRingBuffer::channels() const noexcept
{
  return m_channels;
}

void AudioRingBuffer::pushInterleaved(std::span<const float> samples)
{
  const std::size_t copyCount = std::min(samples.size(), m_storage.size());
  std::copy(samples.begin(), samples.begin() + static_cast<std::ptrdiff_t>(copyCount), m_storage.begin());
}

std::vector<float> AudioRingBuffer::readLatestInterleaved(const std::size_t maxFrames) const
{
  const std::size_t requestedSamples = std::min(maxFrames * m_channels, m_storage.size());
  return std::vector<float>(m_storage.begin(), m_storage.begin() + static_cast<std::ptrdiff_t>(requestedSamples));
}
} // namespace visualizer::transport
