#pragma once
#include <chrono>
#include <mutex>
#include <cstdint>
#include <string>
#include <unordered_map>

class AuthRateLimiter {
public:
	static std::string NormalizeRemoteIp(const std::string &remoteAddress);
	bool IsAuthRateLimited(const std::string &remoteAddress, std::chrono::steady_clock::time_point now) const;
	void RecordAuthFailure(const std::string &remoteAddress, std::chrono::steady_clock::time_point now);
	void ClearAuthFailures(const std::string &remoteAddress);

private:
	mutable std::mutex _authRateLimitMutex;
	struct AuthRateLimitEntry {
		uint32_t failedAttempts = 0;
		std::chrono::steady_clock::time_point lockedUntil{};
		std::chrono::steady_clock::time_point lastSeen{};
	};
	std::unordered_map<std::string, AuthRateLimitEntry> _authRateLimits;
};

inline std::string AuthRateLimiter::NormalizeRemoteIp(const std::string &remoteAddress)
{
	if (remoteAddress.empty())
		return "";
	if (remoteAddress.front() == '[') {
		const auto closeBracket = remoteAddress.find(']');
		if (closeBracket != std::string::npos)
			return remoteAddress.substr(1, closeBracket - 1);
	}
	const auto colon = remoteAddress.rfind(':');
	if (colon != std::string::npos && remoteAddress.find(':') == colon)
		return remoteAddress.substr(0, colon);
	return remoteAddress;
}

inline bool AuthRateLimiter::IsAuthRateLimited(const std::string &remoteAddress, std::chrono::steady_clock::time_point now) const
{
	const std::string ip = NormalizeRemoteIp(remoteAddress);
	if (ip.empty())
		return false;
	std::lock_guard<std::mutex> lock(_authRateLimitMutex);
	const auto it = _authRateLimits.find(ip);
	if (it == _authRateLimits.end())
		return false;
	return now < it->second.lockedUntil;
}

inline void AuthRateLimiter::RecordAuthFailure(const std::string &remoteAddress, std::chrono::steady_clock::time_point now)
{
	const std::string ip = NormalizeRemoteIp(remoteAddress);
	if (ip.empty())
		return;
	std::lock_guard<std::mutex> lock(_authRateLimitMutex);
	constexpr size_t kMaxEntries = 1024;
	if (_authRateLimits.size() >= kMaxEntries && _authRateLimits.find(ip) == _authRateLimits.end()) {
		auto oldest = _authRateLimits.begin();
		for (auto it = _authRateLimits.begin(); it != _authRateLimits.end(); ++it) {
			if (it->second.lastSeen < oldest->second.lastSeen)
				oldest = it;
		}
		if (oldest != _authRateLimits.end())
			_authRateLimits.erase(oldest);
	}
	auto &entry = _authRateLimits[ip];
	if (now >= entry.lastSeen && now - entry.lastSeen >= std::chrono::minutes(10))
		entry = {};
	if (entry.failedAttempts < 9)
		++entry.failedAttempts;
	entry.lastSeen = now;
	constexpr uint32_t kThreshold = 5;
	if (entry.failedAttempts >= kThreshold) {
		const uint32_t exponent = entry.failedAttempts - kThreshold;
		const int seconds = (exponent >= 4) ? 300 : (15 << exponent);
		entry.lockedUntil = now + std::chrono::seconds(seconds);
	}
}

inline void AuthRateLimiter::ClearAuthFailures(const std::string &remoteAddress)
{
	const std::string ip = NormalizeRemoteIp(remoteAddress);
	if (ip.empty())
		return;
	std::lock_guard<std::mutex> lock(_authRateLimitMutex);
	_authRateLimits.erase(ip);
}
