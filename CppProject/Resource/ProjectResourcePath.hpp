#pragma once
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace MotionForge::Resources
{
    namespace fs = std::filesystem;

    inline std::string normalizeSeparators(std::string value)
    {
        std::replace(value.begin(),value.end(),'\\','/');
        return value;
    }

    inline std::string foldAscii(std::string value)
    {
        for(char& ch:value) if(ch>='A' && ch<='Z') ch=static_cast<char>(ch-'A'+'a');
        return value;
    }

    inline bool pathComponentEqual(const fs::path& left,const fs::path& right)
    {
#ifdef _WIN32
        return foldAscii(left.u8string())==foldAscii(right.u8string());
#else
        return left==right;
#endif
    }

    inline bool inside(const fs::path& root,const fs::path& path)
    {
        auto a=root.begin(),b=path.begin();
        for(;a!=root.end();++a,++b)
            if(b==path.end() || !pathComponentEqual(*a,*b)) return false;
        return b!=path.end();
    }

    inline bool absoluteReference(const std::string& text,const fs::path& path)
    {
        return path.is_absolute() || (!text.empty() && text.front()=='/') ||
               (text.size()>=2 && text[1]==':');
    }

    inline bool hasParent(const fs::path& path)
    {
        for(const auto& part:path) if(part=="..") return true;
        return false;
    }

    // Resolve only real files inside the chosen project. Never traverse an
    // external path stored in a project file. A relocated basename is accepted
    // only when it is unique; ambiguity remains a visible missing resource.
    inline std::string resolveProjectFile(const std::string& rootText,const std::string& referenceText,
                                         const std::string& modelBaseText={},std::size_t scanLimit=20000)
    {
        if(rootText.empty() || referenceText.empty() || referenceText.find('\0')!=std::string::npos ||
           referenceText.size()>32768) return {};
        std::error_code ec;
        const auto root=fs::canonical(fs::u8path(normalizeSeparators(rootText)),ec);
        if(ec || !fs::is_directory(root,ec)) return {};
        const auto reference=normalizeSeparators(referenceText);
        const auto ref=fs::u8path(reference);
        if(ref.filename().empty() || ref.filename()=="." || ref.filename()=="..") return {};
        const auto base=fs::u8path(normalizeSeparators(modelBaseText));
        const bool absolute=absoluteReference(reference,ref);
        auto resolve=[&](const fs::path& path)->std::string
        {
            std::error_code local;
            const auto actual=fs::canonical(path,local);
            if(local || !inside(root,actual) || !fs::is_regular_file(actual,local)) return {};
            // Preserve the canonical, root-relative path (actual filename case).
            return actual.lexically_relative(root).generic_u8string();
        };

        std::vector<fs::path> wanted;
        if(!absolute)
        {
            if(base.empty() || !absoluteReference(modelBaseText,base))
                wanted.push_back((base/ref).lexically_normal());
            if(wanted.empty() || wanted.front()!=ref.lexically_normal())
                wanted.push_back(ref.lexically_normal());
            for(const auto& path:wanted)
            {
                const auto found=resolve(root/path);
                if(!found.empty()) return found;
            }
            // Legitimate model-relative ../Texture.png above is allowed when
            // canonicalized inside the root. Don't guess an escaping reference.
            if(hasParent(ref)) return {};
        }
        else if(ref.is_absolute())
        {
            // Only an absolute path that is itself contained in the project is usable.
            // All other legacy absolute paths can be relinked by unique basename.
            auto found=resolve(ref);
            if(!found.empty()) return found;
        }

        std::vector<std::vector<std::string>> exact(wanted.size());
        std::vector<std::string> basename;
        const auto foldedName=foldAscii(ref.filename().u8string());
        auto add=[](std::vector<std::string>& values,const std::string& value)
        {
            if(std::find(values.begin(),values.end(),value)==values.end()) values.push_back(value);
        };
        fs::recursive_directory_iterator iterator(root,fs::directory_options::skip_permission_denied,ec),end;
        std::size_t inspected=0;
        while(!ec && iterator!=end)
        {
            if(inspected++>=scanLimit) return {}; // a partial scan cannot prove uniqueness
            const auto candidate=iterator->path();
            if(iterator->is_regular_file(ec) && !ec && foldAscii(candidate.filename().u8string())==foldedName)
            {
                const auto found=resolve(candidate);
                if(!found.empty())
                {
                    add(basename,found);
                    const auto relative=foldAscii(candidate.lexically_relative(root).generic_u8string());
                    for(std::size_t i=0;i<wanted.size();++i)
                        if(relative==foldAscii(wanted[i].generic_u8string())) add(exact[i],found);
                }
            }
            if(ec) return {};
            iterator.increment(ec);
        }
        if(ec) return {};
        for(const auto& matches:exact)
        {
            if(matches.size()==1) return matches.front();
            if(matches.size()>1) return {};
        }
        return basename.size()==1?basename.front():std::string{};
    }
}
