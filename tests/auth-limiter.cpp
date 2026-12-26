#include <chrono>
#include <cstdio>
#include <string>
#include <unordered_map>

#include "src/websocketserver/AuthRateLimiter.h"
#include "src/utils/Crypto.h"
#include <QCryptographicHash>

int main()
{
	const auto expected =
		QCryptographicHash::hash(QByteArray("secretchallenge"), QCryptographicHash::Sha256).toBase64().toStdString();
	if (!Utils::Crypto::CheckAuthenticationString("secret", "challenge", expected) ||
	    Utils::Crypto::CheckAuthenticationString("secret", "wrong", expected) ||
	    Utils::Crypto::CheckAuthenticationString("secret", "challenge", expected.substr(1)))
		return 1;
	AuthRateLimiter limiter;
	const auto t0 = std::chrono::steady_clock::now();
	const std::string ip = "192.0.2.10";

	for (int i = 0; i < 4; ++i) {
		limiter.RecordAuthFailure(ip, t0);
		if (limiter.IsAuthRateLimited(ip, t0)) {
			std::fprintf(stderr, "Premature lockout at attempt %d\n", i + 1);
			return 1;
		}
	}

	limiter.RecordAuthFailure(ip, t0);
	if (!limiter.IsAuthRateLimited(ip + ":5555", t0 + std::chrono::seconds(1))) {
		std::fprintf(stderr, "Expected lockout after 5 failures\n");
		return 1;
	}
	if (limiter.IsAuthRateLimited(ip, t0 + std::chrono::seconds(20))) {
		std::fprintf(stderr, "Expected lockout to expire after 15s\n");
		return 1;
	}

	limiter.ClearAuthFailures(ip);
	if (limiter.IsAuthRateLimited(ip + ":5555", t0 + std::chrono::seconds(1))) {
		std::fprintf(stderr, "Expected success to clear lockout\n");
		return 1;
	}

	// Escalating lockouts share a key across ports and bracketed IPv6 addresses.
	const auto t1 = t0 + std::chrono::minutes(1);
	for (int i = 0; i < 6; ++i)
		limiter.RecordAuthFailure("[2001:db8::1]:1234", t1);
	if (!limiter.IsAuthRateLimited("[2001:db8::1]:5678", t1 + std::chrono::seconds(29)) ||
	    limiter.IsAuthRateLimited("[2001:db8::1]:5678", t1 + std::chrono::seconds(30)) ||
	    limiter.IsAuthRateLimited("[2001:db8::2]:1234", t1))
		return 1;
	limiter.RecordAuthFailure("[2001:db8::1]:1234", t1 + std::chrono::minutes(11));
	if (limiter.IsAuthRateLimited("[2001:db8::1]:9999", t1 + std::chrono::minutes(11)))
		return 1;

	std::puts("Constant-time auth and IP rate limiter test passed.");
	return 0;
}
