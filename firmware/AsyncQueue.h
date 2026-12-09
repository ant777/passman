#ifndef AsyncQueue_h
#define AsyncQueue_h
#include <Arduino.h> // Required for Arduino-specific types like Serial or String

class AsyncQueue {
  typedef void (*Callback)(AsyncQueue&);
  typedef void (*CallbackFourParams)(AsyncQueue&, String, String, String, String);
  typedef void (*CallbackSixParams)(AsyncQueue&, String, String, String, String, String, String);
  typedef void (*CallbackFiveParams)(AsyncQueue&, String, String, String, String, String);
  typedef void (*CallbackSevenParams)(AsyncQueue&, String, String, String, String, String, String, String);
  typedef void (*CallbackThreeParams)(AsyncQueue&, String, String, String);
  typedef void (*CallbackTwoParams)(AsyncQueue&, String, String);
  typedef void (*CallbackStrIntInt)(AsyncQueue&, String, int, int);
  typedef void (*CallbackStr)(AsyncQueue&, String);
  private:
    Callback _callbackRequestMeta = nullptr;
    CallbackFourParams _callbackSubmitNewPwd = nullptr;
    CallbackSixParams _callbackSubmitNewCard = nullptr;
    CallbackTwoParams _callbackSubmitNewNote = nullptr;
    Callback _callbackDeleteCurrent = nullptr;
    CallbackStrIntInt _callbackSubmitRename = nullptr;
    CallbackStr _callbackDeletePath = nullptr;
    CallbackStr _callbackUpdateMeta = nullptr;
    CallbackStr _callbackRequestList = nullptr;
    CallbackStr _callbackRequestNote = nullptr;
    CallbackFiveParams _callbackUpdatePwd = nullptr;
    CallbackSevenParams _callbackUpdateCard = nullptr;
    CallbackThreeParams _callbackUpdateNote = nullptr;
    CallbackTwoParams _callbackPartUpdateNote = nullptr;
    Callback _callbackAllowConnection = nullptr;
    
    bool enqueueRequestMeta = false;
    
    String newServiceName = "";
    String newLogin = "";
    String newPwdRule = "";
    String newPwd = "";
    String newTitle = "";
    String newName = "";
    String newNumber = "";
    String newExp = "";
    String newCVC = "";
    String newPIN = "";
    
    String newContents = "";
    bool enqueueCreatePwd = false;
    bool enqueueDeleteCurrent = false;
    String enqueueRenameType = "";
    int enqueueRenameFrom = -1;
    int enqueueRenameTo = -1;
    String enqueueRemove = "";
    String enqueueUpdateMeta = "";
    String enqueueSendList = "";
    String enqueueRequestNote = "";
    bool enqueueCreateCard = false;
    bool enqueueCreateNote = false;
    String enqueueUpdatePwd = "";
    String enqueueUpdateCardFlag = "";
    String enqueueUpdateNoteFlag = "";
    String enqueuePartUpdateNoteFlag = "";
    unsigned long   enqueueAllowConnection = 0;
    
    
  public:
    AsyncQueue();
    void tick();
    void onRequestMeta(Callback callback);
    void onSubmitNewPwd(CallbackFourParams callback);
    void onSubmitNewCard(CallbackSixParams callback);
    void onSubmitNewNote(CallbackTwoParams callback);
    void onDeleteCurrent(Callback callback);
    void onSubmitRename(CallbackStrIntInt callback);
    void onDeletePath(CallbackStr callback);
    void onUpdateMeta(CallbackStr callback);
    void onRequestList(CallbackStr callback);
    void onRequestNote(CallbackStr callback);
    void onUpdatePwd(CallbackFiveParams callback);
    void onUpdateCard(CallbackSevenParams callback);
    void onUpdateNote(CallbackThreeParams callback);
    void onPartUpdateNote(CallbackTwoParams callback);
    void onAllowConnection(Callback callback);
    
    void requestMeta();
    void submitNewPwd(String nServiceName, String nLogin, String nPwdRule, String nPwd);
    void submitNewNote(String title, String contents);
    void submitNewCard(String title, String cname, String number, String cexp, String cvc, String pin);
    void deleteCurrent();
    void submitRename(String type, int from, int to);
    void deletePath(String path);
    void updateMeta(String dataStr);
    void requestList(String type);
    void requestNote(String type);
    void updatePwd(String fileName, String nServiceName, String nLogin, String nPwdRule, String nPwd = "");
    void updateCard(String fileName, String title, String cname, String number, String cexp, String cvc, String pin);
    void updateNote(String fileName, String title, String contents);
    void submitPartUpdateNote(String fileName, String contents);
    void allowConnection();
};

#endif
