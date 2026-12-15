/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/Resources/Resource.h>
#include <Rhea/Resources/ResourceList.h>
#include <Psio/Log.h>

namespace rhea {
	
	Resource::~Resource()
	{
		if (m_buf) {
			free(m_buf);
			m_buf = nullptr;
		}
	}

	void Resource::load(orion::ResourceRequest* req, ReadyHandler handler)
	{
		handler(rhea::Error());
	}

	void Resource::buildInstance(const InstanceRequest&, InstanceHandler handler)
	{
		if (handler) {
			ErrorReport report;
			report.addError(Error(Error::Code::UNAVAILABLE, "The requested operation is not implemented.", m_path));
			handler(report, nullptr);
		}
	}

	void Resource::ensureReady(ResourceLoadOptions options, InstanceHandler handler)
	{
		if (handler)
			handler(ErrorReport(), this);
	}
	
	void Resource::prepare(ResourceLoadOptions options, PrepareHandler handler)
	{
		m_prepared = true;
		handler(ErrorReport());
	}

	void Resource::setRaw(size_t buflen, char* buf)
	{
		// delete old content?
		if (m_buf) {
			free(m_buf);
			m_buf = nullptr;
		}

		// reset requested?
		if (buflen && !buf) {
			m_buflen = 0;
			m_buf = nullptr;
		}
		else {
			m_buflen = buflen;
			m_buf = buf;
		}
		m_status = Status::LOADED;
	}

	rhea::Error translateLoadError(orion::Error error, const std::string& rid)
	{
		using Error = rhea::Error;
		using Code = Error::Code;

		Code code = Code::RESOURCE_ERROR;
		std::string message;

		switch (error) {
		case orion::Error::OK:
			return {};
		case orion::Error::REALM_NOT_FOUND:
			code = Code::NOT_FOUND;
			message = "Realm could not be resolved.";
			break;
		case orion::Error::RESOURCE_NOT_FOUND:
			code = Code::NOT_FOUND;
			message = "Resource was not found.";
			break;
		case orion::Error::PATH_NOT_FOUND:
			code = Code::NOT_FOUND;
			message = "Resource path was not found.";
			break;
		case orion::Error::NO_AUTH:
			code = Code::AUTHENTICATION_FAILED;
			message = "Authentication is required or has failed.";
			break;
		case orion::Error::NO_ACCESS:
			code = Code::ACCESS_DENIED;
			message = "Access to the resource was denied.";
			break;
		case orion::Error::CONFIG_ERR:
			code = Code::INVALID_DEFINITION;
			message = "Resource configuration is invalid.";
			break;
		case orion::Error::DATA_INVALID:
			code = Code::INVALID_DATA;
			message = "Resource data is invalid.";
			break;
		case orion::Error::NOT_IMPLEMENTED:
			code = Code::UNAVAILABLE;
			message = "The requested operation is not implemented.";
			break;
		case orion::Error::TRANSPORT_ERROR:
			code = Code::RESOURCE_ERROR;
			message = "Resource transport failed.";
			break;
		case orion::Error::CANCELED:
			code = Code::CANCELED;
			message = "Resource request was canceled.";
			break;
		case orion::Error::SERVER_ERROR:
			code = Code::RESOURCE_ERROR;
			message = "Server error occurred while loading resource.";
			break;
		case orion::Error::TIMEOUT:
			code = Code::TIMEOUT;
			message = "Resource request timed out.";
			break;
		case orion::Error::RATE_LIMITED:
			code = Code::RESOURCE_ERROR;
			message = "Resource request was rate limited.";
			break;
		case orion::Error::UNEXPECTED_RESPONSE:
			code = Code::RESOURCE_ERROR;
			message = "Resource request returned an unexpected response.";
			break;
		case orion::Error::UNKNOWN_ERROR:
			code = Code::RESOURCE_ERROR;
			message = "An unknown resource request error occurred.";
			break;
		case orion::Error::CONNECTION_REFUSED:
			code = Code::CONNECTION_REFUSED;
			message = "Connection refused.";
			break;
		default:
			code = Code::RESOURCE_ERROR;
			message = "Resource loading did not complete successfully.";
			break;
		}

		Error result(code, message, rid);
		result.addContext("request_error", std::to_string(static_cast<int>(error)));
		return result;
	}

}
