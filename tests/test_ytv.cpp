// Host tests for core/ytv: text helpers, request builders and the player-client chain.
// Synthetic data only. The parser tests against captured answers live in RetroTube's repo.
#include "check.h"
#include "../core/ytv.h"
#include <stdio.h>
#include <stdlib.h>

using namespace yt;

static bool Has(const Str& s, const char* sub) { return s.find(sub) != Str::npos; }

static void TestText() {
    Json j;
    CHECK(Json::parse(Str("{\"a\":{\"simpleText\":\"x y\"},\"b\":{\"runs\":[{\"text\":\"p\"},{\"text\":\"q\"}]},"
                          "\"c\":{\"content\":\"vm\"},\"d\":\"plain\"}"), j));
    CHECK_EQ(VText(j.get("a")), "x y");
    CHECK_EQ(VText(j.get("b")), "pq");
    CHECK_EQ(VText(j.get("c")), "vm");
    CHECK_EQ(VText(j.get("d")), "plain");
    CHECK_EQ(VText(j.get("none")), "");
    CHECK_EQ(VideoThumb("abc"), "https://i.ytimg.com/vi/abc/hqdefault.jpg");
}


static void TestRequests() {
    Session s;
    s.visitor = "VIS";
    s.version = "2.20261210.10.00";
    Request r = VSearchRequest(s, "nokia \"808\"", "playlists");
    CHECK_EQ(r.url, "https://www.youtube.com/youtubei/v1/search?prettyPrint=false");
    CHECK(Has(r.body, "\"query\":\"nokia \\\"808\\\"\""));
    CHECK(Has(r.body, "\"params\":\"EgIQAw%3D%3D\""));
    CHECK(Has(r.body, "\"clientName\":\"WEB\""));
    CHECK(Has(r.body, "\"clientVersion\":\"2.20261210.10.00\""));
    CHECK(Has(r.body, "\"visitorData\":\"VIS\""));
    CHECK(Has(r.headers, "X-YouTube-Client-Name: 1"));
    CHECK(Has(r.headers, "X-Goog-Visitor-Id: VIS"));
    CHECK(!Has(r.headers, "Authorization"));
    CHECK(!Has(r.headers, "Cookie"));
    CHECK(!Has(VSearchRequest(s, "x").body, "params"));
    CHECK(Has(VSearchRequest(s, "x", "popular").body, "\"params\":\"CAMSBAgDEAE%3D\""));

    r = VChannelVideosRequest(s, "UCSMOQeBJ2RAnuFungnQOxLg");
    CHECK_EQ(r.url, "https://www.youtube.com/youtubei/v1/browse?prettyPrint=false");
    CHECK(Has(r.body, "\"browseId\":\"UCSMOQeBJ2RAnuFungnQOxLg\""));
    CHECK(Has(r.body, "\"params\":\"EgZ2aWRlb3PyBgQKAjoA\""));
    CHECK(Has(VPlaylistRequest(s, "PL1").body, "\"browseId\":\"VLPL1\""));
    CHECK(Has(VNextRequest(s, "vid1").body, "\"videoId\":\"vid1\""));
    CHECK(Has(VNextRequest(s, "vid1", "PL2").body, "\"playlistId\":\"PL2\""));
    r = VMoreRequest(s, "next", "TOK");
    CHECK_EQ(r.url, "https://www.youtube.com/youtubei/v1/next?prettyPrint=false");
    CHECK(Has(r.body, "\"continuation\":\"TOK\""));

    r = VSuggestRequest("nokia 808");
    CHECK_EQ(r.url, "https://suggestqueries-clients6.youtube.com/complete/search?client=youtube&ds=yt&hl=en&q=nokia%20808");
    CHECK(r.body.empty());

    // player: video field mask, no cookie even when signed in
    s.cookie = "SAPISID=abc/def; SID=zzz";
    s.now = 1700000000;
    const Vec<Client>& cl = DefaultClients();
    CHECK(cl.size() >= 2);
    r = VPlayerRequest(s, cl[0], "aqz-KE-bpKQ");
    CHECK_EQ(r.url, "https://www.youtube.com/youtubei/v1/player?prettyPrint=false");
    CHECK(Has(r.body, "\"videoId\":\"aqz-KE-bpKQ\""));
    CHECK(Has(r.headers, "X-Goog-FieldMask: "));
    CHECK(Has(r.headers, "adaptiveFormats(itag,url,signatureCipher,mimeType,width,height,fps"));
    CHECK(!Has(r.headers, "Cookie"));
    CHECK(!Has(r.headers, "Authorization"));

    // signed in: SAPISIDHASH for the www.youtube.com origin (same vector as the PC probe)
    r = VHomeRequest(s);
    CHECK(Has(r.body, "\"browseId\":\"FEwhat_to_watch\""));
    CHECK(Has(r.headers, "Authorization: SAPISIDHASH 1700000000_747622f274182ecf105054645d6a0093199ab03d"));
    CHECK(Has(r.headers, "Cookie: SAPISID=abc/def; SID=zzz; SOCS=CAI"));
    CHECK(Has(r.headers, "X-Origin: https://www.youtube.com"));
    CHECK(Has(r.headers, "X-Goog-AuthUser: 0"));
    CHECK(Has(VSubscriptionsRequest(s).body, "FEsubscriptions"));
    CHECK(Has(VHistoryRequest(s).body, "FEhistory"));
    CHECK(Has(VWatchLaterRequest(s).body, "\"VLWL\""));
    CHECK(Has(VLikedRequest(s).body, "\"VLLL\""));
    r = VLikeRequest(s, "v9", 1);
    CHECK_EQ(r.url, "https://www.youtube.com/youtubei/v1/like/like?prettyPrint=false");
    CHECK(Has(r.body, "\"target\":{\"videoId\":\"v9\"}"));
    CHECK(Has(VLikeRequest(s, "v9", 0).url, "/like/removelike?"));
    CHECK(Has(VLikeRequest(s, "v9", -1).url, "/like/dislike?"));
    r = VSubscribeRequest(s, "UCabc", true);
    CHECK(Has(r.url, "/subscription/subscribe?"));
    CHECK(Has(r.body, "\"channelIds\":[\"UCabc\"]"));
    CHECK(Has(VSubscribeRequest(s, "UCabc", false).url, "/subscription/unsubscribe?"));

    Str vis, ver;
    ParseVSession("x \"VISITOR_DATA\":\"Cgt%3D\",\"INNERTUBE_CLIENT_VERSION\":\"2.2026\" y", vis, ver);
    CHECK_EQ(vis, "Cgt=");
    CHECK_EQ(ver, "2.2026");
}


static const char* kPlayer =
    "{\"playabilityStatus\":{\"status\":\"OK\"},"
    "\"videoDetails\":{\"videoId\":\"aqz-KE-bpKQ\",\"title\":\"Big Buck Bunny\",\"author\":\"Blender\","
    "\"lengthSeconds\":\"635\",\"isLive\":false},"
    "\"streamingData\":{\"expiresInSeconds\":\"21540\",\"hlsManifestUrl\":\"https://m/hls\","
    "\"formats\":[{\"itag\":18,\"signatureCipher\":\"s=x&url=y\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.42001E, mp4a.40.2\\\"\","
    "\"width\":640,\"height\":360}],"
    "\"adaptiveFormats\":["
    "{\"itag\":299,\"url\":\"https://v/299\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.64002a\\\"\",\"width\":1920,\"height\":1080,\"fps\":60,\"bitrate\":4000000},"
    "{\"itag\":298,\"url\":\"https://v/298\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d4020\\\"\",\"width\":1280,\"height\":720,\"fps\":60,\"bitrate\":2000000},"
    "{\"itag\":135,\"url\":\"https://v/135\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d401f\\\"\",\"width\":854,\"height\":480,\"fps\":30,\"bitrate\":405000,\"contentLength\":\"30000000\"},"
    "{\"itag\":244,\"url\":\"https://v/244\",\"mimeType\":\"video/webm; codecs=\\\"vp9\\\"\",\"width\":854,\"height\":480,\"fps\":30},"
    "{\"itag\":134,\"url\":\"https://v/134\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d401e\\\"\",\"width\":640,\"height\":360,\"fps\":30,\"bitrate\":250000,\"contentLength\":\"18900000\",\"approxDurationMs\":\"634533\",\"qualityLabel\":\"360p\"},"
    "{\"itag\":160,\"url\":\"https://v/160\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d400c\\\"\",\"width\":256,\"height\":144,\"fps\":30},"
    "{\"itag\":251,\"url\":\"https://a/251\",\"mimeType\":\"audio/webm; codecs=\\\"opus\\\"\"},"
    "{\"itag\":139,\"url\":\"https://a/139\",\"mimeType\":\"audio/mp4; codecs=\\\"mp4a.40.5\\\"\",\"contentLength\":\"3900000\"},"
    "{\"itag\":140,\"url\":\"https://a/140-dub\",\"mimeType\":\"audio/mp4; codecs=\\\"mp4a.40.2\\\"\",\"audioTrack\":{\"id\":\"de.3\",\"audioIsDefault\":false}},"
    "{\"itag\":140,\"url\":\"https://a/140\",\"mimeType\":\"audio/mp4; codecs=\\\"mp4a.40.2\\\"\",\"contentLength\":\"10300000\",\"audioTrack\":{\"id\":\"en.4\",\"audioIsDefault\":true}}"
    "]}}";

static void TestPlayer() {
    VPlayer p;
    CHECK(ParseVPlayer(kPlayer, p));
    CHECK_EQ(p.status, "OK");
    CHECK_EQ(p.videoId, "aqz-KE-bpKQ");
    CHECK_EQ(p.title, "Big Buck Bunny");
    CHECK_EQ(p.hls, "https://m/hls");
    CHECK(p.lengthSecs == 635);
    CHECK(p.expires == 21540);
    CHECK(!p.live);
    CHECK(p.formats.size() == 11);
    if (p.formats.size() == 11) {
        CHECK(p.formats[0].itag == 18 && p.formats[0].cipher && p.formats[0].muxed());
        CHECK(p.formats[5].itag == 134 && p.formats[5].isAvc() && !p.formats[5].muxed());
        CHECK(p.formats[5].length == 18900000 && p.formats[5].durationMs == 634533);
        CHECK_EQ(p.formats[5].codecs, "avc1.4d401e");
        CHECK_EQ(p.formats[5].quality, "360p");
        CHECK(!p.formats[4].isAvc());
        CHECK(p.formats[8].isAac() && !p.formats[7].isAac());
        CHECK(!p.formats[9].audioDefault && p.formats[10].audioDefault);
    }
    VFormat v, a;
    CHECK(PickStreams(p, 360, 30, v, a));
    CHECK(v.itag == 134);
    CHECK_EQ(a.url, "https://a/140");          // the default audio track, not the dub
    CHECK(PickStreams(p, 480, 30, v, a) && v.itag == 135);
    CHECK(PickStreams(p, 720, 30, v, a) && v.itag == 135);   // 720p here is 60 fps only
    CHECK(PickStreams(p, 720, 60, v, a) && v.itag == 298);
    CHECK(PickStreams(p, 200, 30, v, a) && v.itag == 160);
    CHECK(PickStreams(p, 100, 30, v, a) && v.itag == 160);   // nothing that low: the lowest
    Vec<int> q;
    Qualities(p, q);
    CHECK(q.size() == 5);
    if (q.size() == 5) CHECK(q[0] == 144 && q[1] == 360 && q[2] == 480 && q[3] == 720 && q[4] == 1080);

    // a wide film: 360 means a 640x360 box; its own height, picked from the list, is exact
    VPlayer wide;
    CHECK(ParseVPlayer("{\"streamingData\":{\"adaptiveFormats\":["
                       "{\"itag\":135,\"url\":\"u\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d401e\\\"\",\"width\":854,\"height\":358,\"fps\":24},"
                       "{\"itag\":134,\"url\":\"u\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d401e\\\"\",\"width\":640,\"height\":268,\"fps\":24},"
                       "{\"itag\":140,\"url\":\"u\",\"mimeType\":\"audio/mp4; codecs=\\\"mp4a.40.2\\\"\"}]}}", wide));
    CHECK(PickStreams(wide, 360, 30, v, a) && v.itag == 134);
    CHECK(PickStreams(wide, 480, 30, v, a) && v.itag == 135);
    CHECK(PickStreams(wide, 358, 30, v, a) && v.itag == 135);

    VPlayer bad;
    CHECK(ParseVPlayer("{\"playabilityStatus\":{\"status\":\"LOGIN_REQUIRED\",\"reason\":\"Sign in\"}}", bad));
    CHECK_EQ(bad.status, "LOGIN_REQUIRED");
    CHECK_EQ(bad.reason, "Sign in");
    CHECK(!PickStreams(bad, 360, 30, v, a));

    // audio-only fallback: 139 when there is no 140
    VPlayer p2;
    CHECK(ParseVPlayer("{\"streamingData\":{\"adaptiveFormats\":["
                       "{\"itag\":134,\"url\":\"u134\",\"mimeType\":\"video/mp4; codecs=\\\"avc1.4d401e\\\"\",\"height\":360,\"fps\":25},"
                       "{\"itag\":139,\"url\":\"u139\",\"mimeType\":\"audio/mp4; codecs=\\\"mp4a.40.5\\\"\"}]}}", p2));
    CHECK(PickStreams(p2, 360, 30, v, a) && a.itag == 139);
}

// Signed-in answers (tools/yt_formats_probe.py --signed-in, 2026-12-14). They are the owner's own
// feeds, so the checks are about shape, not titles.

int main() {
    TestText();
    TestRequests();
    TestPlayer();
    TEST_DONE("ytv");
}
