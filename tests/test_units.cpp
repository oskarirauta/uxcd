// Host-runnable tests for size/target parsing (src/uxcd_units.cpp).
#include "test_helpers.hpp"
#include "uxcd_units.hpp"

int main() {
	// size_to_bytes
	CHECK(uxcd::size_to_bytes("max") == "max");
	CHECK(uxcd::size_to_bytes("0") == "0");
	CHECK(uxcd::size_to_bytes("10") == "10");
	CHECK(uxcd::size_to_bytes("10k") == "10240");
	CHECK(uxcd::size_to_bytes("1K") == "1024");
	CHECK(uxcd::size_to_bytes("256m") == "268435456");
	CHECK(uxcd::size_to_bytes("1M") == "1048576");
	CHECK(uxcd::size_to_bytes("1g") == "1073741824");
	CHECK(uxcd::size_to_bytes("2G") == "2147483648");
	CHECK(uxcd::size_to_bytes("") == "");
	CHECK(uxcd::size_to_bytes("m") == "");
	CHECK(uxcd::size_to_bytes("10x") == "");
	CHECK(uxcd::size_to_bytes("10 ") == "");

	// parse_target: "host:port[/path]"
	{
		std::string h, p;
		int port = -1;
		uxcd::parse_target("example.com:8080/api", h, port, p);
		CHECK(h == "example.com" && port == 8080 && p == "/api");
	}
	{
		std::string h, p = "keep";
		int port = 0;
		uxcd::parse_target("example.com:80", h, port, p);
		CHECK(h == "example.com" && port == 80 && p == "keep");
	}
	{
		std::string h, p;
		int port = -1;
		uxcd::parse_target("example.com", h, port, p);
		CHECK(h == "example.com" && port == -1);   // missing port: untouched
	}
	// Strict: a malformed port leaves `port` unchanged (atoi() yielded 80).
	{
		std::string h, p;
		int port = -1;
		uxcd::parse_target("example.com:80x", h, port, p);
		CHECK(h == "example.com" && port == -1);
	}
	{
		std::string h, p;
		int port = 7;
		uxcd::parse_target("example.com:99999", h, port, p);
		CHECK(h == "example.com" && port == 7);   // out of range: unchanged
	}
	{
		std::string h, p;
		int port = 7;
		uxcd::parse_target("example.com:http/path", h, port, p);
		CHECK(h == "example.com" && port == 7 && p == "/path");
	}

	return test_report("test_units");
}
