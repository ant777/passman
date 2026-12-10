#include "AsyncQueue.h"

AsyncQueue::AsyncQueue() {};
void AsyncQueue::tick() {
  if (enqueueRequestMeta) {
    enqueueRequestMeta = false;
    if (_callbackRequestMeta) _callbackRequestMeta(*this);
  }
  if (enqueueDeleteCurrent) {
    enqueueDeleteCurrent = false;
    if (_callbackDeleteCurrent) _callbackDeleteCurrent(*this);
  }
  if (enqueueRenameType != "") {
    if (_callbackSubmitRename) _callbackSubmitRename(*this, enqueueRenameType, enqueueRenameFrom, enqueueRenameTo);
    enqueueRenameType = "";
    enqueueRenameFrom = -1;
    enqueueRenameTo = -1;
  }
  if (enqueueRemove != "") {
    if (_callbackDeletePath) _callbackDeletePath(*this, enqueueRemove);
    enqueueRemove = "";
  }
  if (enqueueUpdateMeta != "") {
    if (_callbackUpdateMeta) _callbackUpdateMeta(*this, enqueueUpdateMeta);
    enqueueUpdateMeta = "";
  }
  if (enqueueUpdatePwd != "" && newServiceName != "") {
    if (_callbackUpdatePwd) {
      _callbackUpdatePwd(*this, enqueueUpdatePwd, newServiceName, newLogin, newPwdRule, newPwd);
      
      enqueueUpdatePwd = "";
      newServiceName = "";
      newLogin = "";
      newPwdRule = "";
      newPwd = "";
    }
  }
  if (enqueueCreatePwd && newServiceName != "") {
    enqueueCreatePwd = false;
    if (_callbackSubmitNewPwd) {
      _callbackSubmitNewPwd(*this, newServiceName, newLogin, newPwdRule, newPwd);
      
      newServiceName = "";
      newLogin = "";
      newPwdRule = "";
      newPwd = "";
    }
  }
  if (enqueueSendList != "") {
    if (_callbackRequestList) _callbackRequestList(*this, enqueueSendList);
    enqueueSendList = "";
  }
  if (enqueueRequestNote != "") {
    if (_callbackUpdateMeta) _callbackRequestNote(*this, enqueueRequestNote);
    enqueueRequestNote = "";
  }
  if (enqueueCreateCard && newNumber) {
    if (_callbackSubmitNewCard) _callbackSubmitNewCard(*this, newTitle, newName, newNumber, newExp, newCVC, newPIN);
    enqueueCreateCard = false;
    newTitle = "";
    newName = "";
    newNumber = "";
    newCVC = "";
    newPIN = "";
    newExp = "";
  }
  if (enqueueCreateNote && newContents) {
    if (_callbackSubmitNewNote) _callbackSubmitNewNote(*this, newTitle, newContents);
    enqueueCreateNote = false;
    newTitle = "";
    newContents = "";
  }
  if (enqueueUpdateCardFlag != "" ) {
    if (_callbackUpdateCard) _callbackUpdateCard(*this, enqueueUpdateCardFlag, newTitle, newName, newNumber, newExp, newCVC, newPIN);

    enqueueUpdateCardFlag = "";
    newTitle = "";
    newName = "";
    newNumber = "";
    newCVC = "";
    newPIN = "";
    newExp = "";
  }
  if (enqueuePartUpdateNoteFlag != "" && newContents) {
    if (_callbackPartUpdateNote) _callbackPartUpdateNote(*this, enqueuePartUpdateNoteFlag, newContents);
    enqueuePartUpdateNoteFlag = "";
    newContents = "";
  }
  if (enqueueUpdateNoteFlag!= "" ) {
    if (_callbackUpdateNote) _callbackUpdateNote(*this, enqueueUpdateNoteFlag, newTitle, newContents);
    enqueueUpdateNoteFlag = "";
    newTitle = "";
    newContents = "";
  }
  if (enqueueAllowConnection == 1  ) {
    enqueueAllowConnection = millis();
  }
  if (enqueueAllowConnection != 1 && enqueueAllowConnection != 0 && millis() - enqueueAllowConnection > 2000) {
    enqueueAllowConnection = 0;
    if (_callbackAllowConnection) _callbackAllowConnection(*this);
  }
}

void AsyncQueue::onRequestList(CallbackStr callback) {
    _callbackRequestList = callback;
}
void AsyncQueue::onRequestMeta(Callback callback) {
    _callbackRequestMeta = callback;
}
void AsyncQueue::onSubmitNewPwd(CallbackFourParams callback) {
    _callbackSubmitNewPwd = callback;
}
void AsyncQueue::onDeleteCurrent(Callback callback) {
    _callbackDeleteCurrent = callback;
}
void AsyncQueue::onSubmitRename(CallbackStrIntInt callback) {
    _callbackSubmitRename = callback;
}
void AsyncQueue::onDeletePath(CallbackStr callback) {
    _callbackDeletePath = callback;
}
void AsyncQueue::onUpdateMeta(CallbackStr callback) {
    _callbackUpdateMeta = callback;
}
void AsyncQueue::onRequestNote(CallbackStr callback) {
    _callbackRequestNote = callback;
}
void AsyncQueue::onSubmitNewCard(CallbackSixParams callback) {
    _callbackSubmitNewCard = callback;
}
void AsyncQueue::onSubmitNewNote(CallbackTwoParams callback) {
    _callbackSubmitNewNote = callback;
}
void AsyncQueue::onUpdatePwd(CallbackFiveParams callback) {
    _callbackUpdatePwd = callback;
}
void AsyncQueue::onUpdateCard(CallbackSevenParams callback) {
    _callbackUpdateCard = callback;
}
void AsyncQueue::onUpdateNote(CallbackThreeParams callback) {
    _callbackUpdateNote = callback;
}
void AsyncQueue::onPartUpdateNote(CallbackTwoParams callback) {
    _callbackPartUpdateNote = callback;
}
void AsyncQueue::onAllowConnection(Callback callback) {
    _callbackAllowConnection = callback;
}



void AsyncQueue::requestMeta() {
      enqueueRequestMeta = true;
}

void AsyncQueue::deleteCurrent() {
      enqueueDeleteCurrent = true;
}

void AsyncQueue::submitNewPwd(String nServiceName, String nLogin, String nPwdRule, String nPwd) {
  newServiceName = nServiceName;
  newLogin = nLogin;
  newPwdRule = nPwdRule;
  newPwd = nPwd;
  enqueueCreatePwd = true;
}

void AsyncQueue::deletePath(String path) {
  enqueueRemove = path;
}

void AsyncQueue::updateMeta(String dataStr) {
  enqueueUpdateMeta = dataStr;
}

void AsyncQueue::submitRename(String type, int from, int to) {
  enqueueRenameType = type;
  enqueueRenameFrom = from;
  enqueueRenameTo = to;
}
void AsyncQueue::requestList(String type) {
  enqueueSendList = type;
}
void AsyncQueue::requestNote(String id) {
  enqueueRequestNote = id;
}
void AsyncQueue::submitNewCard(String title, String cname, String number, String cexp, String cvc, String pin) {

  newTitle = title;
  newName = cname;
  newNumber = number;
  newExp = cexp;
  newCVC = cvc;
  newPIN = pin;
  enqueueCreateCard = true;
}
void AsyncQueue::submitNewNote(String title, String contents) {
  newTitle = title;
  newContents = contents;
  enqueueCreateNote = true;
}
void AsyncQueue::updatePwd(String fileName, String nServiceName, String nLogin, String nPwdRule, String nPwd) {
  newServiceName = nServiceName;
  newLogin = nLogin;
  newPwdRule = nPwdRule;
  newPwd = nPwd;
  enqueueUpdatePwd = fileName;
}
void AsyncQueue::updateCard(String fileName, String title, String cname, String number, String cexp, String cvc, String pin) {

  newTitle = title;
  newName = cname;
  newNumber = number;
  newExp = cexp;
  newCVC = cvc;
  newPIN = pin;
  enqueueUpdateCardFlag = fileName;
}
void AsyncQueue::updateNote(String fileName, String title, String contents) {
  newTitle = title;
  newContents = contents;
  enqueueUpdateNoteFlag = fileName;
}
void AsyncQueue::submitPartUpdateNote(String fileName, String contents) {
  enqueuePartUpdateNoteFlag = fileName;
  newContents = contents;
}
void AsyncQueue::allowConnection() {
  enqueueAllowConnection = 1;
}
