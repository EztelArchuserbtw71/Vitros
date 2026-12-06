#pragma once
#include <stdexcept>
#include <string>

// Demonstrates: Exception handling + Inheritance.
// Every VIRTOS error derives from VirtosException, so the shell can catch them all in one place.
class VirtosException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class AuthenticationException : public VirtosException {
public:
    using VirtosException::VirtosException;
};

class PermissionDeniedException : public VirtosException {
public:
    using VirtosException::VirtosException;
};

class FileSystemException : public VirtosException {
public:
    using VirtosException::VirtosException;
};

class InvalidCommandException : public VirtosException {
public:
    using VirtosException::VirtosException;
};

class ProgramNotInstalledException : public VirtosException {
public:
    using VirtosException::VirtosException;
};

class NetworkException : public VirtosException {
public:
    using VirtosException::VirtosException;
};
