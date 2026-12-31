#include "catalog.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
int main() {
    using namespace hh;
    auto v=parseCatalog(R"HTML(<html><a href="/xem-phim-muc-than-ky/tap-9-sv1.html">9</a>
    <a class="ep" href='https://hoathinh3d.si/xem-phim-muc-than-ky/tap-115-sv1.html'>115</a>
    <a href="/xem-phim-muc-than-ky/tap-9-sv1.html">9</a>
    <a href="/xem-phim-muc-than-ky/tap-100-sv2.html">VIP</a>
    <a href="https://evil.example/xem-phim-muc-than-ky/tap-8-sv1.html">Other host</a>
    <a href="/xem-phim-muc-than-ky/tap-0-sv1.html">0</a>
    <a href="/xem-phim-muc-than-ky/tap-1-sv1.html?x=foo">1</a>
    <a href="/other/tap-100-sv1.html">other</a>
    <a data-href="/xem-phim-muc-than-ky/tap-79-sv1.html">not href</a>
    <a title="href='/xem-phim-muc-than-ky/tap-80-sv1.html'">not href</a>
    <!-- <a href="/xem-phim-muc-than-ky/tap-81-sv1.html">comment</a> -->
    <script>const str='<a href="/xem-phim-muc-than-ky/tap-82-sv1.html">script</a>';</script></html>)HTML");
    assert(v.size()==2 && v[0].number==115 && v[1].number==9);
    assert(v[0].pageUrl==episodePage(115));
    assert(parseCatalog("error page").empty());
    assert(parseCatalog(std::string(4*1024*1024+1,'a')).empty());
    assert(snapshot().size()==115 && snapshot().front().number==115 && snapshot().back().number==1);
    std::istringstream cache("2\n4\n2\n0\n-1\nBAD\n1\r\n");
    auto cached=readCache(cache);
    assert(cached.size()==3 && cached.front().number==4 && cached.back().number==1);
    assert(validMediaUrl("https://example.org/my-video.mp4"));
    assert(validMediaUrl("https://example.org:8443/master.m3u8?key=abc"));
    assert(!validMediaUrl("http://example.org/a.mp4"));
    assert(!validMediaUrl("file:///etc/passwd"));
    assert(!validMediaUrl("https://someone:password@example.org/a"));
    assert(!validMediaUrl("https://example.org:65536/a"));
    assert(!validMediaUrl("https://example.org:xxx/a"));
    assert(!validMediaUrl("https://example.org/a\n"));
    assert(!validMediaUrl("https://example.org/a b"));
    assert(!validMediaUrl("https:///a"));
    assert(!validMediaUrl("https://example.org"));
    assert(!validMediaUrl("https://example.org\\evil/a"));
    assert(parseNumber("115")==115 && parseNumber("0")==0 && parseNumber("99999")==0 && parseNumber("1x")==0);
    std::istringstream src("115\thttps://example.org/a.m3u8\r\n1\tfile:///bad\n2\thttps://example.org/a.mp4\n0\thttps://example.org/a.mp4\n");
    auto sources=readSources(src);
    assert(sources.size()==2 && sources.count(115) && sources.count(2));
    std::cout<<"PASS: catalog links, filtering, sorting, snapshot, cache, URL validation, and source mapping\n";
}
