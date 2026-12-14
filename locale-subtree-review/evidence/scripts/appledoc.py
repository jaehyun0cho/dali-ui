import json, sys

def inline_text(items, refs):
    out = []
    for it in items or []:
        t = it.get("type")
        if t == "text":
            out.append(it.get("text", ""))
        elif t == "codeVoice":
            out.append("`" + it.get("code", "") + "`")
        elif t == "reference":
            r = refs.get(it.get("identifier", ""), {})
            out.append(r.get("title", it.get("identifier", "")))
        elif t in ("emphasis", "strong", "newTerm"):
            out.append(inline_text(it.get("inlineContent"), refs))
        elif "inlineContent" in it:
            out.append(inline_text(it.get("inlineContent"), refs))
    return "".join(out)

def walk_blocks(blocks, refs, out):
    for b in blocks or []:
        t = b.get("type")
        if t == "paragraph":
            out.append(inline_text(b.get("inlineContent"), refs))
        elif t == "heading":
            out.append("## " + b.get("text", ""))
        elif t == "aside":
            out.append("[" + b.get("style", "aside") + "]")
            walk_blocks(b.get("content"), refs, out)
        elif t in ("unorderedList", "orderedList"):
            for item in b.get("items", []):
                sub = []
                walk_blocks(item.get("content"), refs, sub)
                out.append("- " + " ".join(sub))
        elif t == "codeListing":
            out.append("CODE: " + " | ".join(b.get("code", [])))

for path in sys.argv[1:]:
    with open(path, encoding="utf-8") as f:
        d = json.load(f)
    refs = d.get("references", {})
    md = d.get("metadata", {})
    print("=====", path)
    print("TITLE:", md.get("title"))
    plats = md.get("platforms") or []
    print("PLATFORMS:", ", ".join(f"{p.get('name')} {p.get('introducedAt')}" + (" (deprecated)" if p.get("deprecated") else "") for p in plats))
    print("ABSTRACT:", inline_text(d.get("abstract"), refs))
    out = []
    for sec in d.get("primaryContentSections", []) or []:
        if sec.get("kind") == "content":
            walk_blocks(sec.get("content"), refs, out)
        elif sec.get("kind") == "declarations":
            for dec in sec.get("declarations", []):
                out.append("DECL: " + "".join(tok.get("text", "") for tok in dec.get("tokens", [])))
    for line in out:
        print(line)
