#include "app.h"
#include "searchbar.h"
#include "fenetre.h"
#include "box.h"
#include "HeaderBar.h"
#include "toolbar.h"
#include "calendar.h"
#include "image.h"
#include "frame.h"
#include "switch.h"
#include "Label.h"
#include "textarea.h"
#include "button.h"
#include "entryfield.h"
#include "radio.h"
#include "checkbox.h"
#include "datepicker.h"
#include "dropbutton.h"
#include "dialogbox.h"
#include "menu.h"
#include "sousmenu.h"
#include "actions.h"
#include "c2txt.h"
#include <gtk/gtk.h>
/*
int main(int argc, char **argv)
{
    Generer_Interface_TXT("main_grh.c","interface.txt");
    App_Init(&argc, &argv);
    Actions_Init();
    //Fenetre
    Fenetre *f=Creer_Fenetre("f","hi",600,600);
    Set_Fenetre_Icon(f,"mon_image.png");
    Set_Fenetre_Resizable(f,true);
     Set_Fenetre_BgColor(f,"beige");
    Set_Fenetre_Default_Position(f,POS_CENTRE);
    Construire_Fenetre(f);
    //BOx
    Box *b=Creer_Box("B",ORIENT_VERT,SPACING_NORMAL);
    Set_Box_Scrollable(b,true);
    Set_Box_Size(b,300,300);
    Set_Box_Border(b,10,10,"black");
    Appliquer_Box_Style(b);
    Layout*l=Creer_Layout();
    //LAbel
    MonLabel *labl=Creer_Label("Doha saif dmd me ----");
    Set_Layout_HAlign(l,CENTER);
    Appliquer_Layout(l,labl->Widget);
    //Button
    Button *btn=Creer_Button("b","hi word");
    Set_Button_BorderRadius(btn,10);
    Set_Button_Action(btn,"dialog_image");
    Set_Button_Background(btn,"photo.jpg");
    Appliquer_Button_Style(btn);
    //Entry

    EntryField *et=Creer_EntryField("et");
    Set_EntryField_Placeholder(et,"ecrire nom comme Doha");
    Set_EntryField_MaxLength(et,100);
    Appliquer_EntryField_Style(et);
    EntryField *et1=Creer_EntryField("et1");
    Set_EntryField_Placeholder(et1,"ecrire mots de passe");
    Set_EntryField_MaxLength(et1,100);
    Set_EntryField_Visible(et1,false);
     Appliquer_EntryField_Style(et1);

     TextArea *text =Creer_TextArea("text");
     Set_TextArea_WrapMode(text,true);
     Set_TextArea_Size(text,100,100);
     Set_TextArea_Border(text,10,10,"black");
     Appliquer_TextArea_Style(text);
     //CheckBox
     GroupeCheckBox *GC = Creer_Groupe_CheckBox("grpcheck");
     CheckBox *c1=Creer_CheckBox("c1","natation");
     CheckBox *c2=Creer_CheckBox("C2","sport ");
     CheckBox *c3=Creer_CheckBox("c3","Lire");
     Ajouter_CheckBox(GC,c1);
     Ajouter_CheckBox(GC,c2);
     Ajouter_CheckBox(GC,c3);

     Frame *frame1 =Creer_Frame("frame","Loisir");
     Set_Frame_Child(frame1,Get_GroupeCheckBox_Widget(GC,ORIENT_VERT,5));
     Set_Frame_Size(frame1,80,80);
     Appliquer_Frame_Style(frame1);

     //RadioBox
     GroupeRadio *GR=Creer_Groupe_Radio("grpRadio");
     RadioButton *r1=Creer_RadioButton("r1","option1");
     RadioButton *r2=Creer_RadioButton("r2","option2");
     RadioButton *r3=Creer_RadioButton("r3","option3");
     Ajouter_RadioButton(GR,r1);
     Ajouter_RadioButton(GR,r2);
     Ajouter_RadioButton(GR,r3);

     //Switch Button
     SwitchButton *S =Creer_SwitchButton("switch");
     Set_SwitchButton_Action(S,"theme_basculer");
     Construire_SwitchButton(S);
     //DropButton
     Layout *l1=Creer_Layout();
     DropButton *drb=Creer_DropButton("dropbut","OPtion");
     DropButton_Ajouter_Item(drb,"option1");
     DropButton_Ajouter_Item(drb,"option2");
     DropButton_Ajouter_Item(drb,"option3");
     DropButton_Ajouter_Item(drb,"option4");
     Set_Layout_HAlign(l1,CENTER);
     Appliquer_Layout (l1,drb->Widget);

     //Datepicker
     DatePicker *date=Creer_DatePicker("date");
      Set_DatePicker_Titre(date,"Date");
      Set_DatePicker_BorderColor(date,"black");
      Appliquer_DatePicker_Style(date);

      //calendirie
      Calendar *calend=Creer_Calendar_Integre(f->Widget,NULL,NULL);
       Calendar_Set_Size (calend,300,300);

       //Image
       Image *img =Creer_Image("img");
       Set_Image_Chemin(img,"photo.jpg");
       Set_Image_Taille(img,200,200);
       Construire_Image(img);

       //searchBar
       SearchBar *search =Creer_SearchBar("search");
       Construire_SearchBar(search);

       //Progressbar

       //TOOLBAR
       Toolbar *tool =Creer_Toolbar("tool");
       Afficher_ToolBar_Action(tool,true,true,true,true);
       //TABLE
       //mENU SOUS MENU
   Menu *M = Creer_Menu("M");

    SousMenu *m1 = Creer_SlousMenu("m1", "MonChoix");
    Ajouter_SousMenu_Menu(M, m1);
    SousMenu *m2 = Creer_SousMenu("m2", "votreChoix");
        Ajouter_Item_SousMenu(m2, "m21", "Sous choix1", NULL, NULL);
        SousMenu *m22 = Creer_SousMenu("m22", "Sous choix2");
            SM_MODE_HORIZ(m22);
            Ajouter_Item_SousMenu(m22, "m221", "choix221", NULL, NULL);
            Ajouter_Item_SousMenu(m22, "m222", "choix222", NULL, NULL);
            Ajouter_Item_SousMenu(m22, "m223", "choix223", NULL, NULL);
        Ajouter_SousMenu_SousMenu(m2, m22);
        Ajouter_Item_SousMenu(m2, "m23", "Sous choix3", NULL, NULL);
    Ajouter_SousMenu_Menu(M, m2);
    SousMenu *m3 = Creer_SousMenu("m3", "LeurChoix");
    Ajouter_SousMenu_Menu(M, m3);
Construire_Menu(M);


       //HEADERbAR
       HeaderBar *hb=Creer_HeaderBar("hb","Test fonctions gtk+");
       Set_HeaderBar_BgColor(hb,"beige");
       HeaderBar_Add_Button(hb,ICON_HOME,ICON_DROITE );
       Appliquer_HeaderBar_Style(hb);



    Ajouter_Box(b,et->Widget);
    Ajouter_Box(b,et1->Widget);
    Ajouter_Box(b,labl->Widget);
    Ajouter_Box(b,btn->Widget);
    Ajouter_Box(b,Get_TextArea_Widget(text));
    Ajouter_Widget_Fenetre(f,hb->Widget);
    Ajouter_Widget_Fenetre(f,tool->Widget);
    Ajouter_Widget_Fenetre(f,M->Widget);
    Ajouter_Widget_Fenetre(f,search->Widget);
    Ajouter_Widget_Fenetre(f,Get_Box_Container(b));
    Ajouter_Widget_Fenetre(f,frame1->Widget);
    Ajouter_Widget_Fenetre(f,Get_GroupeRadio_Widget(GR,ORIENT_HORIZ,4));
    Ajouter_Widget_Fenetre(f,Get_SwitchButton_Widget(S));
    Ajouter_Widget_Fenetre(f,drb->Widget);
    Ajouter_Widget_Fenetre(f,date->Widget);
    Ajouter_Widget_Fenetre(f,calend->Widget);
    Ajouter_Widget_Fenetre(f,Get_Image_Widget(img));

    Afficher_Fenetre(f);
    gtk_main();
    return 0;
}



#include "app.h"
#include "ui_loader.h"
#include <stdio.h>

int main(int argc, char *argv[])
{
    App_Init(&argc, &argv);
    const char *fichier = (argc > 1) ? argv[1] : "interface_controle.txt";
    Fenetre *f = UI_Charger_Fichier(fichier);
    if (!f) {
        fprintf(stderr, "Erreur : impossible de charger '%s'\n", fichier);
        return 1;
    }
    Afficher_Fenetre(f);
    App_Lancer();
    Detruire_Fenetre(f);
    return 0;
}
*/

