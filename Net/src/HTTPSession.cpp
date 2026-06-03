//
// HTTPSession.cpp
//
// Library: Net
// Package: HTTP
// Module:  HTTPSession
//
// Copyright (c) 2005-2006, Applied Informatics Software Engineering GmbH.
// and Contributors.
//
// SPDX-License-Identifier:	BSL-1.0
//


#include "Poco/Net/HTTPSession.h"
#include "Poco/Net/SocketStream.h"
#include "Poco/Net/NetException.h"
#include "Poco/Exception.h"


namespace Poco {
namespace Net {


namespace {

class SessionSocketStreamBuf: public SocketStreamBuf
{
public:
	SessionSocketStreamBuf(const StreamSocket& socket):
		SocketStreamBuf(socket),
		_socket(socket)
	{
	}

	~SessionSocketStreamBuf()
	{
	}

protected:
	int readFromDevice(char* buffer, std::streamsize length)
	{
		try
		{
			return SocketStreamBuf::readFromDevice(buffer, length);
		}
		catch (Poco::TimeoutException&)
		{
			_socket.close();
			throw;
		}
		catch (Poco::IOException&)
		{
			_socket.close();
			throw;
		}
	}

	int writeToDevice(const char* buffer, std::streamsize length)
	{
		try
		{
			return SocketStreamBuf::writeToDevice(buffer, length);
		}
		catch (Poco::TimeoutException&)
		{
			_socket.close();
			throw;
		}
		catch (Poco::IOException&)
		{
			_socket.close();
			throw;
		}
	}

private:
	StreamSocket _socket;
};

class SessionSocketStream: public SocketStream
{
public:
	SessionSocketStream(const StreamSocket& socket):
		SocketStream(socket),
		_buf(socket)
	{
		rdbuf(&_buf);
	}

	~SessionSocketStream()
	{
	}

private:
	SessionSocketStreamBuf _buf;
};

} // namespace


HTTPSession::HTTPSession(const StreamSocket& socket, bool keepAlive):
	_socket(socket),
	_keepAlive(keepAlive),
	_pStream(0)
{
}


HTTPSession::~HTTPSession()
{
	close();
}


void HTTPSession::setKeepAlive(bool keepAlive)
{
	_keepAlive = keepAlive;
}


void HTTPSession::setTimeout(const Poco::Timespan& timeout)
{
	_socket.setReceiveTimeout(timeout);
	_socket.setSendTimeout(timeout);
}


Poco::Timespan HTTPSession::getTimeout() const
{
	return _socket.getReceiveTimeout();
}


bool HTTPSession::connected() const
{
	return _socket.impl()->initialized() && (_pStream ? !_pStream->bad() : true);
}


void HTTPSession::close()
{
	delete _pStream;
	_pStream = 0;
	_socket.close();
}


void HTTPSession::attachSocket(const StreamSocket& socket)
{
	_socket = socket;
	delete _pStream;
	_pStream = 0;
}


StreamSocket HTTPSession::detachSocket()
{
	StreamSocket oldSocket = _socket;
	_socket = StreamSocket();
	delete _pStream;
	_pStream = 0;
	return oldSocket;
}


SocketStream& HTTPSession::socketStream()
{
	if (!_pStream)
		_pStream = new SessionSocketStream(_socket);
	return *_pStream;
}


void HTTPSession::abort()
{
	_socket.shutdown();
	close();
}


} } // namespace Poco::Net