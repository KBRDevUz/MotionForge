function file_dialog_open_project()
{
	return file_dialog_open(text_get("file_dialog/open/project") + " (*.miproject; *.miobject; *.zip; *.mproj; *.mani; *.prisma; *.proj; *.pobject; *.pclip; *.bbmodel)|*.miproject;*.miobject;*.zip;*.mproj;*.mani;*.prisma;*.proj;*.pobject;*.pclip;*.bbmodel|" + text_get("file_dialog/open/backup") + " (*.backup*; *.mbackup*)|*.backup*;*.mbackup*", "", setting_project_folder, text_get("file_dialog/open/project_caption"))
}

