function file_dialog_open_pack()
{
    var fn = file_dialog_open(text_get("file_dialog/open/pack") + " (*.zip; *.jar; *.mcpack)|*.zip;*.jar;*.mcpack", "", "", text_get("file_dialog/open/pack_caption"));
    if (is_cpp() && file_exists_lib(fn))
    {
        var prepared = motionforge_resource_pack_prepare(fn, packs_directory_get());
        if (!file_exists_lib(prepared))
        {
            show_message(prepared)
            return ""
        }
        return prepared
    }
    return fn
}
