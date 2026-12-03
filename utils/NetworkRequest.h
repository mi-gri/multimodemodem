// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_NETWORKREQUEST_H
#define M3_NETWORKREQUEST_H

#include <QNetworkRequest>

// Common settings for every outgoing m³ HTTP(S) request.
// Qt 6 negotiates HTTP/2 by default. With Qt 6.12.1 HTTP/2 requests to the
// OSM tile server stalled until the transfer timeout while HTTP/1.1 answered
// in a few hundred ms (03.12.2026); Qt 5 used HTTP/1.1. m³ sends few small
// requests, so HTTP/1.1 everywhere also keeps the Qt HTTP/2 code (several
// recent Qt advisories) out of reach.
inline void m3PrepareRequest(QNetworkRequest &request)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
#endif
}

#endif // M3_NETWORKREQUEST_H
